#include "remesher.h"
#include <fstream>
#include <unordered_map>
#include <cmath>

void Remesher::loadInput(const std::string& path) {
    inputMesh.clear();
    inputMesh.loadOBJ(path);
    bvh.build(inputMesh);
}

void Remesher::addGuide(const std::vector<glm::vec3>& pts) {
    if (!pts.empty()) guides.push_back({pts});
}

void Remesher::clearGuides() {
    guides.clear();
}

void Remesher::remesh(int subdivisions) {
    if (inputMesh.triangles.empty()) return;

    resultMesh = inputMesh;

    for (int s = 0; s < subdivisions; ++s) {
        Mesh newMesh;
        std::unordered_map<uint64_t, uint32_t> edgeMid;

        auto getMid = [&](uint32_t a, uint32_t b) -> uint32_t {
            uint64_t key = ((uint64_t)std::min(a,b) << 32) | std::max(a,b);
            auto it = edgeMid.find(key);
            if (it != edgeMid.end()) return it->second;
            Vertex v;
            v.position = (resultMesh.vertices[a].position + resultMesh.vertices[b].position) * 0.5f;
            v.normal = glm::normalize(resultMesh.vertices[a].normal + resultMesh.vertices[b].normal);
            uint32_t idx = (uint32_t)newMesh.vertices.size();
            newMesh.vertices.push_back(v);
            edgeMid[key] = idx;
            return idx;
        };

        for (const auto& t : resultMesh.triangles) {
            uint32_t m0 = getMid(t.v[0], t.v[1]);
            uint32_t m1 = getMid(t.v[1], t.v[2]);
            uint32_t m2 = getMid(t.v[2], t.v[0]);

            Vertex cent;
            cent.position = (resultMesh.vertices[t.v[0]].position + resultMesh.vertices[t.v[1]].position + resultMesh.vertices[t.v[2]].position) / 3.0f;
            cent.normal = glm::normalize(resultMesh.vertices[t.v[0]].normal + resultMesh.vertices[t.v[1]].normal + resultMesh.vertices[t.v[2]].normal);
            uint32_t c = (uint32_t)newMesh.vertices.size();
            newMesh.vertices.push_back(cent);

            Triangle q1{{t.v[0], m0, c}}; newMesh.triangles.push_back(q1);
            Triangle q2{{m0, t.v[1], c}}; newMesh.triangles.push_back(q2);
            Triangle q3{{t.v[1], m1, c}}; newMesh.triangles.push_back(q3);
            Triangle q4{{m1, t.v[2], c}}; newMesh.triangles.push_back(q4);
            Triangle q5{{t.v[2], m2, c}}; newMesh.triangles.push_back(q5);
            Triangle q6{{m2, t.v[0], c}}; newMesh.triangles.push_back(q6);
        }
        resultMesh = std::move(newMesh);
        resultMesh.computeNormals();
    }

    projectToSurface(resultMesh);
    relaxOnSurface(resultMesh, 20);
    snapToGuides(resultMesh);
    applySymmetry(resultMesh);
    extractSingularities();
    resultMesh.uploadToGPU();
}

void Remesher::projectToSurface(Mesh& mesh) {
    for (auto& v : mesh.vertices) {
        Ray ray{v.position + v.normal * 0.1f, -v.normal};
        Hit hit;
        if (bvh.intersect(ray, hit)) {
            v.position = bvh.getPointOnMesh(hit);
        }
    }
}

void Remesher::relaxOnSurface(Mesh& mesh, int iterations) {
    std::vector<std::vector<uint32_t>> adj(mesh.vertices.size());
    for (const auto& t : mesh.triangles) {
        for (int i = 0; i < 3; ++i) {
            for (int j = 0; j < 3; ++j) {
                if (i != j) adj[t.v[i]].push_back(t.v[j]);
            }
        }
    }

    for (int iter = 0; iter < iterations; ++iter) {
        std::vector<glm::vec3> newPos(mesh.vertices.size());
        for (size_t i = 0; i < mesh.vertices.size(); ++i) {
            if (adj[i].empty()) { newPos[i] = mesh.vertices[i].position; continue; }
            glm::vec3 avg(0);
            for (uint32_t n : adj[i]) avg += mesh.vertices[n].position;
            avg /= (float)adj[i].size();
            glm::vec3 disp = avg - mesh.vertices[i].position;
            disp = disp - mesh.vertices[i].normal * glm::dot(disp, mesh.vertices[i].normal);
            newPos[i] = mesh.vertices[i].position + disp * 0.5f;
        }
        for (size_t i = 0; i < mesh.vertices.size(); ++i) mesh.vertices[i].position = newPos[i];
        projectToSurface(mesh);
    }
    mesh.computeNormals();
}

void Remesher::snapToGuides(Mesh& mesh) {
    if (guides.empty()) return;
    for (auto& v : mesh.vertices) {
        float bestDist = 1e30f;
        glm::vec3 bestPt = v.position;
        for (const auto& g : guides) {
            for (const auto& p : g.points) {
                float d = glm::distance(p, v.position);
                if (d < bestDist && d < 0.05f) {
                    bestDist = d;
                    bestPt = p;
                }
            }
        }
        if (bestDist < 0.05f) v.position = bestPt;
    }
}

void Remesher::applySymmetry(Mesh& mesh) {
    if (!symmetry.enabled) return;
    size_t n = mesh.vertices.size();
    for (size_t i = 0; i < n; ++i) {
        Vertex v = mesh.vertices[i];
        v.position = symmetry.mirror(v.position);
        int idx = (int)symmetry.axis;
        v.normal[idx] = -v.normal[idx];
        mesh.vertices.push_back(v);
    }
    size_t tn = mesh.triangles.size();
    for (size_t i = 0; i < tn; ++i) {
        Triangle t = mesh.triangles[i];
        for (int j = 0; j < 3; ++j) t.v[j] += (uint32_t)n;
        std::swap(t.v[0], t.v[1]);
        mesh.triangles.push_back(t);
    }
    mesh.computeNormals();
}

void Remesher::extractSingularities() {
    singularities.clear();
    resultMesh.computeValence();
    for (size_t i = 0; i < resultMesh.vertices.size(); ++i) {
        int val = resultMesh.vertices[i].valence;
        if (val != 4 && val != 0) {
            Singularity s;
            s.position = resultMesh.vertices[i].position;
            s.valence = val;
            s.vertexIndex = (uint32_t)i;
            singularities.push_back(s);
        }
    }
}

void Remesher::moveSingularity(size_t idx, const glm::vec3& newPos) {
    if (idx >= singularities.size()) return;
    singularities[idx].position = newPos;
    if (singularities[idx].vertexIndex < resultMesh.vertices.size()) {
        resultMesh.vertices[singularities[idx].vertexIndex].position = newPos;
    }
}

void Remesher::exportOBJ(const std::string& path) const {
    std::ofstream f(path);
    for (const auto& v : resultMesh.vertices) {
        f << "v " << v.position.x << " " << v.position.y << " " << v.position.z << "\n";
        f << "vn " << v.normal.x << " " << v.normal.y << " " << v.normal.z << "\n";
    }
    for (const auto& t : resultMesh.triangles) {
        f << "f " << t.v[0]+1 << "//" << t.v[0]+1 << " "
          << t.v[1]+1 << "//" << t.v[1]+1 << " "
          << t.v[2]+1 << "//" << t.v[2]+1 << "\n";
    }
}

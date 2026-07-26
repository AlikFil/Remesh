#include "mesh.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <algorithm>
#include <GL/gl.h>

bool Mesh::loadOBJ(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) return false;

    std::vector<glm::vec3> tempVerts;
    std::vector<glm::vec3> tempNormals;
    std::vector<uint32_t> vIndices, nIndices;

    std::string line;
    while (std::getline(file, line)) {
        std::istringstream iss(line);
        std::string prefix;
        iss >> prefix;

        if (prefix == "v") {
            glm::vec3 v; iss >> v.x >> v.y >> v.z;
            tempVerts.push_back(v);
        } else if (prefix == "vn") {
            glm::vec3 n; iss >> n.x >> n.y >> n.z;
            tempNormals.push_back(n);
        } else if (prefix == "f") {
            std::string s;
            uint32_t iv[3], in[3] = {0,0,0};
            for (int i = 0; i < 3; ++i) {
                iss >> s;
                size_t p1 = s.find('/');
                size_t p2 = s.find('/', p1+1);
                iv[i] = (uint32_t)std::stoul(s.substr(0, p1)) - 1;
                if (p2 != std::string::npos && p2 + 1 < s.size()) {
                    in[i] = (uint32_t)std::stoul(s.substr(p2+1)) - 1;
                }
            }
            vIndices.push_back(iv[0]); vIndices.push_back(iv[1]); vIndices.push_back(iv[2]);
            nIndices.push_back(in[0]); nIndices.push_back(in[1]); nIndices.push_back(in[2]);
        }
    }

    vertices.resize(tempVerts.size());
    for (size_t i = 0; i < tempVerts.size(); ++i) {
        vertices[i].position = tempVerts[i];
        vertices[i].normal = glm::vec3(0,1,0);
    }

    triangles.reserve(vIndices.size() / 3);
    for (size_t i = 0; i < vIndices.size(); i += 3) {
        Triangle t;
        t.v[0] = vIndices[i]; t.v[1] = vIndices[i+1]; t.v[2] = vIndices[i+2];
        triangles.push_back(t);
        if (!nIndices.empty() && nIndices[i] < tempNormals.size()) {
            vertices[t.v[0]].normal = tempNormals[nIndices[i]];
            vertices[t.v[1]].normal = tempNormals[nIndices[i+1]];
            vertices[t.v[2]].normal = tempNormals[nIndices[i+2]];
        }
    }

    if (nIndices.empty()) computeNormals();
    computeValence();
    return true;
}

void Mesh::computeNormals() {
    for (auto& v : vertices) v.normal = glm::vec3(0);
    for (const auto& t : triangles) {
        glm::vec3 a = vertices[t.v[1]].position - vertices[t.v[0]].position;
        glm::vec3 b = vertices[t.v[2]].position - vertices[t.v[0]].position;
        glm::vec3 n = glm::normalize(glm::cross(a, b));
        for (int i = 0; i < 3; ++i) vertices[t.v[i]].normal += n;
    }
    for (auto& v : vertices) v.normal = glm::normalize(v.normal);
}

void Mesh::computeValence() {
    for (auto& v : vertices) v.valence = 0;
    for (const auto& t : triangles) {
        for (int i = 0; i < 3; ++i) vertices[t.v[i]].valence++;
    }
}

void Mesh::clear() {
    vertices.clear();
    triangles.clear();
    gpuReady = false;
}

void Mesh::uploadToGPU() {
    if (!vbo) glGenBuffers(1, &vbo);
    if (!ibo) glGenBuffers(1, &ibo);

    std::vector<float> data;
    data.reserve(vertices.size() * 6);
    for (const auto& v : vertices) {
        data.push_back(v.position.x); data.push_back(v.position.y); data.push_back(v.position.z);
        data.push_back(v.normal.x);   data.push_back(v.normal.y);   data.push_back(v.normal.z);
    }

    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, data.size() * sizeof(float), data.data(), GL_STATIC_DRAW);

    std::vector<uint32_t> indices;
    indices.reserve(triangles.size() * 3);
    for (const auto& t : triangles) {
        indices.push_back(t.v[0]);
        indices.push_back(t.v[1]);
        indices.push_back(t.v[2]);
    }

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(uint32_t), indices.data(), GL_STATIC_DRAW);
    gpuReady = true;
}

void Mesh::draw() const {
    if (!gpuReady) return;
    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_NORMAL_ARRAY);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glVertexPointer(3, GL_FLOAT, 6 * sizeof(float), (void*)0);
    glNormalPointer(GL_FLOAT, 6 * sizeof(float), (void*)(3 * sizeof(float)));
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);
    glDrawElements(GL_TRIANGLES, (GLsizei)(triangles.size() * 3), GL_UNSIGNED_INT, 0);
    glDisableClientState(GL_VERTEX_ARRAY);
    glDisableClientState(GL_NORMAL_ARRAY);
}

void Mesh::drawWireframe() const {
    if (!gpuReady) return;
    glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    draw();
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
}

#include "bvh.h"
#include <algorithm>
#include <cmath>

void AABB::expand(const glm::vec3& p) {
    mn = glm::min(mn, p);
    mx = glm::max(mx, p);
}

bool AABB::intersect(const Ray& r, float& tmin) const {
    float t1 = (mn.x - r.origin.x) / r.dir.x;
    float t2 = (mx.x - r.origin.x) / r.dir.x;
    float t3 = (mn.y - r.origin.y) / r.dir.y;
    float t4 = (mx.y - r.origin.y) / r.dir.y;
    float t5 = (mn.z - r.origin.z) / r.dir.z;
    float t6 = (mx.z - r.origin.z) / r.dir.z;

    float tmax = std::min(std::min(std::max(t1, t2), std::max(t3, t4)), std::max(t5, t6));
    tmin = std::max(std::max(std::min(t1, t2), std::min(t3, t4)), std::min(t5, t6));
    if (tmax < 0 || tmin > tmax) return false;
    tmin = tmin < 0 ? 0 : tmin;
    return true;
}

void BVH::build(const Mesh& m) {
    mesh = &m;
    triIndices.resize(m.triangles.size());
    for (size_t i = 0; i < m.triangles.size(); ++i) triIndices[i] = (uint32_t)i;
    nodes.reserve(m.triangles.size() * 2);
    nodes.emplace_back();
    uint32_t root = 0;
    buildNode(0, (uint32_t)triIndices.size(), root);
}

uint32_t BVH::buildNode(uint32_t start, uint32_t count, uint32_t& nodeIdx) {
    uint32_t idx = nodeIdx;
    BVHNode& node = nodes[idx];
    node.start = start;
    node.count = count;

    for (uint32_t i = start; i < start + count; ++i) {
        const auto& t = mesh->triangles[triIndices[i]];
        for (int j = 0; j < 3; ++j) node.box.expand(mesh->vertices[t.v[j]].position);
    }

    if (count <= 4) return idx;

    glm::vec3 size = node.box.mx - node.box.mn;
    int axis = 0;
    if (size.y > size.x) axis = 1;
    if (size.z > size[axis]) axis = 2;

    uint32_t mid = start + count / 2;
    std::nth_element(triIndices.begin() + start, triIndices.begin() + mid, triIndices.begin() + start + count,
        [&](uint32_t a, uint32_t b) {
            const auto& ta = mesh->triangles[a];
            const auto& tb = mesh->triangles[b];
            glm::vec3 ca = (mesh->vertices[ta.v[0]].position + mesh->vertices[ta.v[1]].position + mesh->vertices[ta.v[2]].position) / 3.0f;
            glm::vec3 cb = (mesh->vertices[tb.v[0]].position + mesh->vertices[tb.v[1]].position + mesh->vertices[tb.v[2]].position) / 3.0f;
            return ca[axis] < cb[axis];
        });

    node.count = 0;
    nodes.emplace_back();
    nodes.emplace_back();
    node.left = ++nodeIdx;
    buildNode(start, mid - start, node.left);
    node.right = ++nodeIdx;
    buildNode(mid, start + count - mid, node.right);
    return idx;
}

bool BVH::intersect(const Ray& ray, Hit& out) const {
    bool hit = false;
    uint32_t stack[64];
    int sp = 0;
    stack[sp++] = 0;

    while (sp > 0) {
        uint32_t idx = stack[--sp];
        const BVHNode& node = nodes[idx];
        float tmin;
        if (!node.box.intersect(ray, tmin) || tmin > out.t) continue;

        if (node.isLeaf()) {
            for (uint32_t i = node.start; i < node.start + node.count; ++i) {
                const auto& t = mesh->triangles[triIndices[i]];
                const glm::vec3& v0 = mesh->vertices[t.v[0]].position;
                const glm::vec3& v1 = mesh->vertices[t.v[1]].position;
                const glm::vec3& v2 = mesh->vertices[t.v[2]].position;

                glm::vec3 e1 = v1 - v0;
                glm::vec3 e2 = v2 - v0;
                glm::vec3 h = glm::cross(ray.dir, e2);
                float a = glm::dot(e1, h);
                if (std::abs(a) < 1e-6f) continue;

                float f = 1.0f / a;
                glm::vec3 s = ray.origin - v0;
                float u = f * glm::dot(s, h);
                if (u < 0.0f || u > 1.0f) continue;

                glm::vec3 q = glm::cross(s, e1);
                float v = f * glm::dot(ray.dir, q);
                if (v < 0.0f || u + v > 1.0f) continue;

                float dist = f * glm::dot(e2, q);
                if (dist > 1e-4f && dist < out.t) {
                    out.t = dist;
                    out.triIndex = triIndices[i];
                    out.u = u;
                    out.v = v;
                    out.w = 1.0f - u - v;
                    hit = true;
                }
            }
        } else {
            stack[sp++] = node.left;
            stack[sp++] = node.right;
        }
    }
    return hit;
}

glm::vec3 BVH::getPointOnMesh(const Hit& hit) const {
    const auto& t = mesh->triangles[hit.triIndex];
    return mesh->vertices[t.v[0]].position * hit.w +
           mesh->vertices[t.v[1]].position * hit.u +
           mesh->vertices[t.v[2]].position * hit.v;
}

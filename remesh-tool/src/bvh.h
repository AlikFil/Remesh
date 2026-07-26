#pragma once
#include "mesh.h"
#include <glm/glm.hpp>
#include <vector>

struct Ray {
    glm::vec3 origin;
    glm::vec3 dir;
};

struct Hit {
    float t = 1e30f;
    uint32_t triIndex = 0;
    float u = 0, v = 0, w = 0;
};

struct AABB {
    glm::vec3 mn, mx;
    AABB() : mn(1e30f), mx(-1e30f) {}
    void expand(const glm::vec3& p);
    bool intersect(const Ray& r, float& tmin) const;
};

struct BVHNode {
    AABB box;
    uint32_t left = 0, right = 0;
    uint32_t start = 0, count = 0;
    bool isLeaf() const { return count > 0; }
};

class BVH {
public:
    void build(const Mesh& mesh);
    bool intersect(const Ray& ray, Hit& out) const;
    glm::vec3 getPointOnMesh(const Hit& hit) const;

private:
    const Mesh* mesh = nullptr;
    std::vector<BVHNode> nodes;
    std::vector<uint32_t> triIndices;
    uint32_t buildNode(uint32_t start, uint32_t count, uint32_t& nodeIdx);
};

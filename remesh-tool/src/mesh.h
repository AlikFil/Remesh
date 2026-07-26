#pragma once
#include <vector>
#include <string>
#include <glm/glm.hpp>

struct Vertex {
    glm::vec3 position;
    glm::vec3 normal;
    int valence = 0;
};

struct Triangle {
    uint32_t v[3];
};

class Mesh {
public:
    std::vector<Vertex> vertices;
    std::vector<Triangle> triangles;

    bool loadOBJ(const std::string& path);
    void computeNormals();
    void computeValence();
    void clear();
    void uploadToGPU();
    void draw() const;
    void drawWireframe() const;

private:
    unsigned int vbo = 0, ibo = 0;
    bool gpuReady = false;
};

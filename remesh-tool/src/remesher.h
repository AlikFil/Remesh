#pragma once
#include "mesh.h"
#include "bvh.h"
#include "symmetry.h"
#include <vector>
#include <string>
#include <glm/glm.hpp>

struct GuideCurve {
    std::vector<glm::vec3> points;
};

struct Singularity {
    glm::vec3 position;
    int valence = 0;
    uint32_t vertexIndex = 0;
};

class Remesher {
public:
    Mesh inputMesh;
    Mesh resultMesh;
    BVH bvh;
    std::vector<GuideCurve> guides;
    std::vector<Singularity> singularities;
    Symmetry symmetry;

    void loadInput(const std::string& path);
    void addGuide(const std::vector<glm::vec3>& pts);
    void clearGuides();
    void remesh(int subdivisions = 2);
    void moveSingularity(size_t idx, const glm::vec3& newPos);
    void exportOBJ(const std::string& path) const;

private:
    void projectToSurface(Mesh& mesh);
    void relaxOnSurface(Mesh& mesh, int iterations);
    void snapToGuides(Mesh& mesh);
    void applySymmetry(Mesh& mesh);
    void extractSingularities();
};

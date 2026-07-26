#pragma once
#include <glm/glm.hpp>
#include <vector>

enum class SymAxis { X, Y, Z };

class Symmetry {
public:
    bool enabled = false;
    SymAxis axis = SymAxis::X;
    float plane = 0.0f;

    glm::vec3 mirror(const glm::vec3& p) const;
    void apply(std::vector<glm::vec3>& points) const;
};

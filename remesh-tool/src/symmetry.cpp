#include "symmetry.h"

glm::vec3 Symmetry::mirror(const glm::vec3& p) const {
    glm::vec3 r = p;
    if (enabled) {
        int idx = (int)axis;
        r[idx] = 2.0f * plane - r[idx];
    }
    return r;
}

void Symmetry::apply(std::vector<glm::vec3>& points) const {
    if (!enabled) return;
    size_t n = points.size();
    for (size_t i = 0; i < n; ++i) {
        points.push_back(mirror(points[i]));
    }
}

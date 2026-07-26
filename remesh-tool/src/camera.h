#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "bvh.h"

class Camera {
public:
    glm::vec3 target = glm::vec3(0);
    float distance = 5.0f;
    float yaw = 0.0f;
    float pitch = 0.5f;
    float fov = 45.0f;

    glm::mat4 getView() const;
    glm::mat4 getProjection(float aspect) const;
    glm::vec3 getPosition() const;
    void orbit(float dx, float dy);
    void zoom(float delta);
    void pan(float dx, float dy);
    Ray getRay(float mouseX, float mouseY, int width, int height) const;
};

#include "camera.h"

glm::mat4 Camera::getView() const {
    return glm::lookAt(getPosition(), target, glm::vec3(0, 1, 0));
}

glm::mat4 Camera::getProjection(float aspect) const {
    return glm::perspective(glm::radians(fov), aspect, 0.1f, 1000.0f);
}

glm::vec3 Camera::getPosition() const {
    float cy = cos(yaw), sy = sin(yaw);
    float cp = cos(pitch), sp = sin(pitch);
    glm::vec3 offset = glm::vec3(cy * cp, sp, sy * cp) * distance;
    return target + offset;
}

void Camera::orbit(float dx, float dy) {
    yaw += dx * 0.01f;
    pitch += dy * 0.01f;
    pitch = glm::clamp(pitch, -1.5f, 1.5f);
}

void Camera::zoom(float delta) {
    distance *= (1.0f - delta * 0.1f);
    if (distance < 0.1f) distance = 0.1f;
    if (distance > 1000.0f) distance = 1000.0f;
}

void Camera::pan(float dx, float dy) {
    glm::vec3 fwd = glm::normalize(target - getPosition());
    glm::vec3 right = glm::normalize(glm::cross(fwd, glm::vec3(0, 1, 0)));
    glm::vec3 up = glm::vec3(0, 1, 0);
    target += right * dx * 0.01f * distance + up * dy * 0.01f * distance;
}

Ray Camera::getRay(float mouseX, float mouseY, int width, int height) const {
    float x = (2.0f * mouseX / width - 1.0f);
    float y = (1.0f - 2.0f * mouseY / height);
    float tanFov = tan(glm::radians(fov) * 0.5f);
    x *= tanFov * (float)width / height;
    y *= tanFov;

    glm::mat4 invView = glm::inverse(getView());
    glm::vec3 origin = getPosition();
    glm::vec3 dir = glm::normalize(glm::vec3(invView * glm::vec4(x, y, -1, 0)));
    return {origin, dir};
}

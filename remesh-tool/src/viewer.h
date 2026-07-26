#pragma once
#include "mesh.h"
#include "camera.h"
#include "remesher.h"
#include <GLFW/glfw3.h>

class Viewer {
public:
    Viewer();
    ~Viewer();
    bool init(int w, int h);
    void run();

private:
    GLFWwindow* window = nullptr;
    int width = 1280, height = 720;
    Camera camera;
    Remesher remesher;

    bool mouseLeft = false, mouseRight = false;
    double lastMX = 0, lastMY = 0;
    bool drawGuides = true;
    bool drawSingularities = true;
    bool drawWireframe = true;
    bool guideMode = false;
    bool singularityMode = false;
    int selectedSingularity = -1;
    std::vector<glm::vec3> currentGuide;

    void render();
    void renderUI();
    void handleInput();
    void renderGuides();
    void renderSingularities();
    void pickSingularity(float mx, float my);
    void pickGuidePoint(float mx, float my);
};

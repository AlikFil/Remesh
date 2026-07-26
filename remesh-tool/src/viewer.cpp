#include "viewer.h"
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl2.h"
#include <GL/gl.h>
#include <GL/glu.h>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>

static float g_scrollY = 0.0f;
static void scrollCallback(GLFWwindow*, double, double yoffset) {
    g_scrollY += (float)yoffset;
}

Viewer::Viewer() {}
Viewer::~Viewer() {
    ImGui_ImplOpenGL2_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    if (window) glfwDestroyWindow(window);
    glfwTerminate();
}

bool Viewer::init(int w, int h) {
    width = w; height = h;
    if (!glfwInit()) return false;
    window = glfwCreateWindow(w, h, "Remesh Tool", nullptr, nullptr);
    if (!window) return false;
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);
    glfwSetScrollCallback(window, scrollCallback);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    ImGui::StyleColorsDark();
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL2_Init();

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_COLOR_MATERIAL);
    glClearColor(0.12f, 0.12f, 0.14f, 1.0f);

    return true;
}

void Viewer::run() {
    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();
        handleInput();

        ImGui_ImplOpenGL2_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();
        renderUI();

        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        render();
        ImGui::Render();
        ImGui_ImplOpenGL2_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(window);
    }
}

void Viewer::render() {
    glViewport(0, 0, width, height);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glm::mat4 proj = camera.getProjection((float)width / height);
    glMultMatrixf(glm::value_ptr(proj));

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glm::mat4 view = camera.getView();
    glMultMatrixf(glm::value_ptr(view));

    GLfloat lightPos[] = {5, 10, 5, 0};
    glLightfv(GL_LIGHT0, GL_POSITION, lightPos);

    // Input mesh (ghost)
    if (!remesher.inputMesh.triangles.empty()) {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glColor4f(0.5f, 0.5f, 0.6f, 0.25f);
        remesher.inputMesh.draw();
        glDisable(GL_BLEND);
    }

    // Result mesh
    if (!remesher.resultMesh.triangles.empty()) {
        glColor3f(0.85f, 0.85f, 0.85f);
        remesher.resultMesh.draw();
        if (drawWireframe) {
            glColor3f(0.2f, 0.5f, 1.0f);
            glDisable(GL_LIGHTING);
            glLineWidth(1.0f);
            remesher.resultMesh.drawWireframe();
            glEnable(GL_LIGHTING);
        }
    }

    glDisable(GL_LIGHTING);
    if (drawGuides) renderGuides();
    if (drawSingularities) renderSingularities();
    glEnable(GL_LIGHTING);
}

void Viewer::renderGuides() {
    glColor3f(0.0f, 1.0f, 0.3f);
    glLineWidth(3.0f);
    for (const auto& g : remesher.guides) {
        if (g.points.size() < 2) continue;
        glBegin(GL_LINE_STRIP);
        for (const auto& p : g.points) glVertex3fv(glm::value_ptr(p));
        glEnd();
    }
    if (currentGuide.size() > 1) {
        glColor3f(0.5f, 1.0f, 0.5f);
        glBegin(GL_LINE_STRIP);
        for (const auto& p : currentGuide) glVertex3fv(glm::value_ptr(p));
        glEnd();
    }
    glLineWidth(1.0f);
}

void Viewer::renderSingularities() {
    for (const auto& s : remesher.singularities) {
        if (s.valence == 5) glColor3f(1.0f, 0.0f, 0.0f);
        else if (s.valence == 6) glColor3f(1.0f, 1.0f, 0.0f);
        else if (s.valence == 3) glColor3f(0.0f, 0.5f, 1.0f);
        else glColor3f(1.0f, 0.0f, 1.0f);

        glPushMatrix();
        glTranslatef(s.position.x, s.position.y, s.position.z);
        GLUquadric* q = gluNewQuadric();
        float r = 0.015f * camera.distance;
        if (r < 0.01f) r = 0.01f;
        if (r > 0.5f) r = 0.5f;
        gluSphere(q, r, 16, 16);
        gluDeleteQuadric(q);
        glPopMatrix();
    }
}

void Viewer::renderUI() {
    ImGui::SetNextWindowPos(ImVec2(10, 10), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(320, 450), ImGuiCond_FirstUseEver);
    ImGui::Begin("Remesh Tool");

    static char pathBuf[256] = "mesh.obj";
    ImGui::InputText("OBJ Path", pathBuf, 256);
    if (ImGui::Button("Load Mesh", ImVec2(280, 28))) {
        remesher.loadInput(pathBuf);
        remesher.inputMesh.uploadToGPU();
    }

    ImGui::Separator();
    ImGui::Checkbox("Symmetry", &remesher.symmetry.enabled);
    if (remesher.symmetry.enabled) {
        const char* axes[] = {"X", "Y", "Z"};
        int axis = (int)remesher.symmetry.axis;
        ImGui::Combo("Axis", &axis, axes, 3);
        remesher.symmetry.axis = (SymAxis)axis;
        ImGui::SliderFloat("Plane", &remesher.symmetry.plane, -5.0f, 5.0f);
    }

    ImGui::Separator();
    ImGui::Checkbox("Wireframe", &drawWireframe);
    ImGui::Checkbox("Guides", &drawGuides);
    ImGui::Checkbox("Singularities", &drawSingularities);

    ImGui::Separator();
    if (ImGui::Button(guideMode ? "Guide: ON" : "Guide: OFF", ImVec2(135, 30))) {
        guideMode = !guideMode;
        if (guideMode) singularityMode = false;
        currentGuide.clear();
    }
    ImGui::SameLine();
    if (ImGui::Button(singularityMode ? "Sing: ON" : "Sing: OFF", ImVec2(135, 30))) {
        singularityMode = !singularityMode;
        if (singularityMode) guideMode = false;
        selectedSingularity = -1;
    }

    if (guideMode) ImGui::TextColored(ImVec4(0,1,0,1), "SHIFT + LMB drag to draw");
    if (singularityMode) ImGui::TextColored(ImVec4(1,1,0,1), "LMB to pick, drag to move");

    ImGui::Separator();
    static int subdivs = 2;
    ImGui::SliderInt("Subdivisions", &subdivs, 1, 4);
    if (ImGui::Button("REmesh", ImVec2(280, 40))) {
        remesher.remesh(subdivs);
    }

    if (ImGui::Button("Export Result OBJ", ImVec2(280, 28))) {
        remesher.exportOBJ("output_remesh.obj");
    }
    if (ImGui::Button("Clear Guides", ImVec2(280, 24))) {
        remesher.clearGuides();
        currentGuide.clear();
    }

    ImGui::Separator();
    ImGui::Text("Input verts:  %zu", remesher.inputMesh.vertices.size());
    ImGui::Text("Result verts: %zu", remesher.resultMesh.vertices.size());
    ImGui::Text("Singularities: %zu", remesher.singularities.size());

    ImGui::End();
}

void Viewer::handleInput() {
    ImGuiIO& io = ImGui::GetIO();
    double mx, my;
    glfwGetCursorPos(window, &mx, &my);
    float fmx = (float)mx, fmy = (float)my;

    bool left = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
    bool right = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS;
    bool shift = glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_RIGHT_SHIFT) == GLFW_PRESS;

    if (g_scrollY != 0.0f) {
        camera.zoom(g_scrollY);
        g_scrollY = 0.0f;
    }

    if (!io.WantCaptureMouse) {
        if (left && !mouseLeft) {
            if (guideMode && shift) {
                currentGuide.clear();
                pickGuidePoint(fmx, fmy);
            } else if (singularityMode) {
                pickSingularity(fmx, fmy);
            }
        }

        if (left && mouseLeft) {
            if (guideMode && shift) {
                pickGuidePoint(fmx, fmy);
            } else if (singularityMode && selectedSingularity >= 0) {
                Ray ray = camera.getRay(fmx, fmy, width, height);
                Hit hit;
                if (remesher.bvh.intersect(ray, hit)) {
                    glm::vec3 newPos = remesher.bvh.getPointOnMesh(hit);
                    remesher.moveSingularity(selectedSingularity, newPos);
                    remesher.resultMesh.uploadToGPU();
                }
            } else if (!guideMode && !singularityMode) {
                camera.orbit((float)(mx - lastMX), (float)(my - lastMY));
            }
        }

        if (right && mouseRight) {
            camera.pan((float)(mx - lastMX), (float)(my - lastMY));
        }
    }

    if (!left && mouseLeft && guideMode && shift && !currentGuide.empty()) {
        remesher.addGuide(currentGuide);
        if (remesher.symmetry.enabled) {
            std::vector<glm::vec3> mirrored;
            for (auto& p : currentGuide) mirrored.push_back(remesher.symmetry.mirror(p));
            remesher.addGuide(mirrored);
        }
        currentGuide.clear();
    }

    mouseLeft = left;
    mouseRight = right;
    lastMX = mx;
    lastMY = my;
}

void Viewer::pickSingularity(float mx, float my) {
    Ray ray = camera.getRay(mx, my, width, height);
    float bestDist = 1e30f;
    selectedSingularity = -1;

    for (size_t i = 0; i < remesher.singularities.size(); ++i) {
        glm::vec3 oc = ray.origin - remesher.singularities[i].position;
        float b = glm::dot(oc, ray.dir);
        float c = glm::dot(oc, oc) - 0.02f * 0.02f * camera.distance * camera.distance;
        float disc = b*b - c;
        if (disc > 0) {
            float dist = -b - sqrtf(disc);
            if (dist > 0 && dist < bestDist) {
                bestDist = dist;
                selectedSingularity = (int)i;
            }
        }
    }
}

void Viewer::pickGuidePoint(float mx, float my) {
    Ray ray = camera.getRay(mx, my, width, height);
    Hit hit;
    if (remesher.bvh.intersect(ray, hit)) {
        glm::vec3 pt = remesher.bvh.getPointOnMesh(hit);
        if (currentGuide.empty() || glm::distance(pt, currentGuide.back()) > 0.005f) {
            currentGuide.push_back(pt);
        }
    }
}

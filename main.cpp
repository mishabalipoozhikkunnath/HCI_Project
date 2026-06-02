#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <iostream>
#include <string>
#include <atomic>
#include "Camera.h"
#include "Shader.h"
#include "Terrain.h"
#include "Texture.h"
#include "Model.h"
#include "Enemy.h"
#include "ScreenshotThread.h"
#include "Audio.h"

std::atomic<bool> takeScreenshot{false};
std::atomic<bool> shoot{false};

Camera camera(glm::vec3(0.0f, 60.0f, 0.0f));

float lastX = 640.0f, lastY = 360.0f;
bool firstMouse = true;
bool mouseCaptured = true;
int screenWidth = 1280, screenHeight = 720;

void mouseCallback(GLFWwindow* window, double xpos, double ypos) {
    if (!mouseCaptured) return;
    if (firstMouse) {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
    }
    float xOffset =  (xpos - lastX);
    float yOffset = -(ypos - lastY);
    lastX = xpos;
    lastY = ypos;
    camera.processMouse(xOffset, yOffset);
}

void framebufferSizeCallback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
}

void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    if (key == GLFW_KEY_SPACE && action == GLFW_PRESS)
        shoot = true;
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
        mouseCaptured = !mouseCaptured;
        if (mouseCaptured) {
            glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
            firstMouse = true;
        } else {
            glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
        }
    }
    if (key == GLFW_KEY_F12 && action == GLFW_PRESS)
        takeScreenshot = true;
}

int main() {
    if (!glfwInit()) {
        std::cerr << "Failed to init GLFW" << std::endl;
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);

    GLFWwindow* window = glfwCreateWindow(1280, 720, "HCI Project", nullptr, nullptr);
    if (!window) {
        std::cerr << "Failed to create window" << std::endl;
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);
    glfwSetCursorPosCallback(window, mouseCallback);
    glfwSetKeyCallback(window, keyCallback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "Failed to init GLAD" << std::endl;
        return -1;
    }

    glEnable(GL_DEPTH_TEST);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::StyleColorsDark();
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 410");

    std::string glVersion  = (const char*)glGetString(GL_VERSION);
    std::string glRenderer = (const char*)glGetString(GL_RENDERER);

    Shader shader("../shaders/basic.vert", "../shaders/basic.frag");
    Terrain terrain("../resources/heightmap.png");
    Texture grassTex("../resources/grass.jpg");
    Texture rockTex("../resources/rock.jpg");
    Texture snowTex("../resources/snow.jpg");
    Shader modelShader("../shaders/model.vert", "../shaders/model.frag");
    Model rockModel("../resources/models/nature/rock_largeA.obj");
    Model treeModel("../resources/models/nature/tree_pineDefaultA.obj");
    Model characterModel("../resources/models/characters/characterMedium.fbx");

    ScreenshotThread screenshotThread;
    int screenshotCount = 0;
    float screenshotNotifyTimer = 0.0f;
    std::string lastScreenshotPath;

    std::vector<glm::vec3> rockPositions = {
        { 20.0f, 0.0f,  30.0f},
        {-40.0f, 0.0f, -20.0f},
        { 60.0f, 0.0f, -50.0f},
        {-30.0f, 0.0f,  60.0f},
        { 10.0f, 0.0f, -80.0f},
    };

    std::vector<glm::vec3> treePositions = {
        { 15.0f, 0.0f,  20.0f},
        {-25.0f, 0.0f, -35.0f},
        { 50.0f, 0.0f,  10.0f},
        {-60.0f, 0.0f,  40.0f},
        { 30.0f, 0.0f, -60.0f},
        {-10.0f, 0.0f,  70.0f},
        { 70.0f, 0.0f, -30.0f},
        {-80.0f, 0.0f, -10.0f},
    };

    glm::vec3 lightDir   = glm::vec3(-0.5f, -1.0f, -0.5f);
    glm::vec3 lightColor = glm::vec3(1.0f,  0.95f,  0.8f);

    std::vector<Enemy> enemies = {
        Enemy(glm::vec3( 30.0f, 0.0f,  30.0f)),
        Enemy(glm::vec3(-50.0f, 0.0f,  20.0f), 2.0f),
        Enemy(glm::vec3( 60.0f, 0.0f, -40.0f), 4.0f),
        Enemy(glm::vec3(-20.0f, 0.0f, -60.0f), 3.5f),
        Enemy(glm::vec3( 80.0f, 0.0f,  10.0f), 2.5f),
        Enemy(glm::vec3( -30.0f, 0.0f,  70.0f), 3.0f),
        Enemy(glm::vec3( -40.0f, 0.0f,  0.0f), 5.0f),
        Enemy(glm::vec3( 80.0f, 0.0f,  0.0f), 1.5f),
        Enemy(glm::vec3( 20.0f, 0.0f,  50.0f), 4.0f),
    };

    // Audio setup
    Audio audio;
    ALuint ambientBuf  = audio.loadWAV("../resources/sounds/ambient.wav");
    ALuint enemyBuf    = audio.loadWAV("../resources/sounds/zombie_general.wav");
    ALuint gunshotBuf  = audio.loadWAV("../resources/sounds/gunshot.wav");
    ALuint dyingBuf    = audio.loadWAV("../resources/sounds/dying_zombie.wav");

    ALuint ambientSrc = audio.createSource(ambientBuf, true, 0.3f);
    alSourcei(ambientSrc, AL_SOURCE_RELATIVE, AL_TRUE);
    audio.playSource(ambientSrc);

    std::vector<ALuint> enemySources;
    for (auto & enemie : enemies) {
        ALuint src = audio.createSource(enemyBuf, true, 0.6f);
        alSourcef(src, AL_REFERENCE_DISTANCE, 10.0f);
        alSourcef(src, AL_MAX_DISTANCE, 80.0f);
        alSourcef(src, AL_ROLLOFF_FACTOR, 1.5f);
        audio.updateSource(src, enemie.position);
        audio.playSource(src);
        enemySources.push_back(src);
    }

    ALuint gunshotSrc = audio.createSource(gunshotBuf, false, 1.0f);
    ALuint dyingSrc   = audio.createSource(dyingBuf,   false, 1.0f);

    float lightAngle = 0.0f;
    double prevTime = glfwGetTime();
    float fps = 0.0f;
    float delta = 0.0f;

    while (!glfwWindowShouldClose(window)) {
        double currentTime = glfwGetTime();
        delta = (float)(currentTime - prevTime);
        prevTime = currentTime;
        fps = 1.0f / delta;

        glfwGetFramebufferSize(window, &screenWidth, &screenHeight);

        bool w = glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS;
        bool s = glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS;
        bool a = glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS;
        bool d = glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS;
        camera.processKeyboard(w, s, a, d, delta);
        camera.position.y = terrain.getHeightAt(camera.position.x, camera.position.z) + 2.0f;

        // Update audio
        audio.updateListener(camera.position, camera.front, camera.up);
        for (int i = 0; i < (int)enemies.size(); i++)
            audio.updateSource(enemySources[i], enemies[i].position);

        glClearColor(0.05f, 0.05f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // Shoot
        if (shoot) {
            shoot = false;
            audio.updateSource(gunshotSrc, camera.position);
            audio.playSource(gunshotSrc);
        }

        // Moving directional light
        lightAngle += delta * 0.2f;
        lightDir = glm::vec3(sin(lightAngle), -1.0f, cos(lightAngle));

        // Spotlight
        glm::vec3 spotPos         = camera.position;
        glm::vec3 spotDir         = camera.front;
        glm::vec3 spotColor       = glm::vec3(1.0f, 0.95f, 0.8f);
        float spotCutoff          = cos(glm::radians(20.0f));
        float spotOuterCutoff     = cos(glm::radians(27.0f));

        glm::mat4 view       = camera.getViewMatrix();
        glm::mat4 projection = glm::perspective(glm::radians(45.0f),
                                static_cast<float>(screenWidth) / static_cast<float>(screenHeight),
                                0.1f, 1000.0f);

        // Draw terrain
        shader.use();
        shader.setMat4("model", glm::mat4(1.0f));
        shader.setMat4("view", view);
        shader.setMat4("projection", projection);
        shader.setVec3("spotPos", spotPos);
        shader.setVec3("spotDir", spotDir);
        shader.setVec3("spotColor", spotColor);
        shader.setFloat("spotCutoff", spotCutoff);
        shader.setFloat("spotOuterCutoff", spotOuterCutoff);
        grassTex.bind(0);
        rockTex.bind(1);
        snowTex.bind(2);
        shader.setInt("grassTex", 0);
        shader.setInt("rockTex",  1);
        shader.setInt("snowTex",  2);
        terrain.draw();

        // Setup model shader
        modelShader.use();
        modelShader.setMat4("view", view);
        modelShader.setMat4("projection", projection);
        modelShader.setVec3("lightDir", lightDir);
        modelShader.setVec3("lightColor", lightColor);
        modelShader.setVec3("spotPos", spotPos);
        modelShader.setVec3("spotDir", spotDir);
        modelShader.setVec3("spotColor", spotColor);
        modelShader.setFloat("spotCutoff", spotCutoff);
        modelShader.setFloat("spotOuterCutoff", spotOuterCutoff);

        // Draw rocks
        modelShader.setVec3("objectColor", glm::vec3(0.6f, 0.55f, 0.5f));
        for (auto& pos : rockPositions) {
            pos.y = terrain.getHeightAt(pos.x, pos.z);
            glm::mat4 m = glm::mat4(1.0f);
            m = glm::translate(m, pos);
            m = glm::scale(m, glm::vec3(3.0f));
            modelShader.setMat4("model", m);
            rockModel.draw();
        }

        // Draw trees
        modelShader.setVec3("objectColor", glm::vec3(0.2f, 0.5f, 0.15f));
        for (auto& pos : treePositions) {
            float h = terrain.getHeightAt(pos.x, pos.z);
            float normalizedH = h / terrain.heightScale;
            if (normalizedH < 0.65f) {
                pos.y = h;
                glm::mat4 m = glm::mat4(1.0f);
                m = glm::translate(m, pos);
                m = glm::scale(m, glm::vec3(5.0f));
                modelShader.setMat4("model", m);
                treeModel.draw();
            }
        }

        // Update and draw enemies
        modelShader.setVec3("objectColor", glm::vec3(0.8f, 0.3f, 0.3f));
        for (auto& enemy : enemies) {
            float h = terrain.getHeightAt(enemy.position.x, enemy.position.z);
            enemy.update(camera.position, delta, h);
            modelShader.setMat4("model", enemy.getModelMatrix());
            characterModel.draw();
        }

        // Screenshot
        if (takeScreenshot) {
            takeScreenshot = false;
            std::vector<uint8_t> pixels(screenWidth * screenHeight * 3);
            glReadPixels(0, 0, screenWidth, screenHeight, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
            lastScreenshotPath = "../screenshot_" + std::to_string(screenshotCount++) + ".png";
            screenshotThread.capture(std::move(pixels), screenWidth, screenHeight, lastScreenshotPath);
            screenshotNotifyTimer = 3.0f;
        }
        if (screenshotNotifyTimer > 0.0f)
            screenshotNotifyTimer -= delta;

        // ImGui
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        ImGui::Begin("Debug");
        ImGui::Text("GL Version: %s", glVersion.c_str());
        ImGui::Text("Profile: Core");
        ImGui::Text("Renderer: %s", glRenderer.c_str());
        ImGui::Text("FPS: %.1f", fps);
        ImGui::Text("Camera: (%.1f, %.1f, %.1f)", camera.position.x, camera.position.y, camera.position.z);
        ImGui::Text("Direction: (%.2f, %.2f, %.2f)", camera.front.x, camera.front.y, camera.front.z);
        ImGui::Text("Enemies: %d", (int)enemies.size());
        ImGui::End();

        if (screenshotNotifyTimer > 0.0f) {
            float alpha = glm::min(1.0f, screenshotNotifyTimer);
            ImGui::SetNextWindowPos(ImVec2(10, ImGui::GetIO().DisplaySize.y - 40), ImGuiCond_Always);
            ImGui::SetNextWindowBgAlpha(alpha * 0.8f);
            ImGui::Begin("##screenshot", nullptr,
                ImGuiWindowFlags_NoDecoration |
                ImGuiWindowFlags_NoInputs |
                ImGuiWindowFlags_NoMove |
                ImGuiWindowFlags_AlwaysAutoResize);
            ImGui::TextColored(ImVec4(0.4f, 1.0f, 0.4f, alpha), "Screenshot saved: %s", lastScreenshotPath.c_str());
            ImGui::End();
        }

        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwTerminate();
    return 0;
}
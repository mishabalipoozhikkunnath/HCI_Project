#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <iostream>
#include <string>
#include <cstdlib> //to create rand() function
#include <atomic>
#include "RasterThread.h"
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
bool vsyncEnabled = true;
bool msaaEnabled = true;
int windowedX = 100, windowedY = 100;
int windowedW = 1280, windowedH = 720;
bool isFullscreen = false;
int playerHealth = 10;
int playerScore = 0;
float damageTimer = 0.0f;
float redFlashTimer = 0.0f;
bool gameOver = false;
bool ghostAlive = true;
float ghostRespawnTimer = 0.0f;
glm::vec3 ghostPosition(0.0f, 0.0f, 15.0f);
float ghostAngle = 0.0f;
float ghostWanderTimer = 0.0f;
glm::vec3 ghostDirection(1.0f, 0.0f, 0.0f);
float ghostDamageTimer = 0.0f;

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
    if (key == GLFW_KEY_F10 && action == GLFW_PRESS) {
    isFullscreen = !isFullscreen;
    if (isFullscreen) {
        glfwGetWindowPos(window, &windowedX, &windowedY);
        glfwGetWindowSize(window, &windowedW, &windowedH);
        GLFWmonitor* monitor = glfwGetPrimaryMonitor();
        const GLFWvidmode* mode = glfwGetVideoMode(monitor);
        glfwSetWindowMonitor(window, monitor, 0, 0, mode->width, mode->height, mode->refreshRate);
    } else {
        glfwSetWindowMonitor(window, nullptr, windowedX, windowedY, windowedW, windowedH, 0);
    }
}
}
void scrollCallback(GLFWwindow* window, double xoffset, double yoffset) {
    camera.fov -= (float)yoffset * 2.0f;
    if (camera.fov < 10.0f) camera.fov = 10.0f;
    if (camera.fov > 90.0f) camera.fov = 90.0f;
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
    glfwSetScrollCallback(window, scrollCallback);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "Failed to init GLAD" << std::endl;
        return -1;
    }

    glEnable(GL_DEPTH_TEST);
    // GL Debug output
    //glEnable(GL_DEBUG_OUTPUT);
    //glDebugMessageCallback([](GLenum source, GLenum type, GLuint id,
    //    GLenum severity, GLsizei length, const GLchar* message,
    //    const void* userParam) {
    //    if (severity != GL_DEBUG_SEVERITY_NOTIFICATION)
    //    std::cerr << "GL DEBUG: " << message << std::endl;
    //}, nullptr);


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
    RasterThread rasterThread;
    int rasterFrameCounter = 0;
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
        //set_boundry (collission) Player boundary collision - keep player on terrain
        float terrainSize = 128.0f;
        if (camera.position.x < -terrainSize) camera.position.x = -terrainSize;
        if (camera.position.x >  terrainSize) camera.position.x =  terrainSize;
        if (camera.position.z < -terrainSize) camera.position.z = -terrainSize;
        if (camera.position.z >  terrainSize) camera.position.z =  terrainSize;
        // Damage system - lose health if zombie is close for 2 seconds
        if (!gameOver) {
            bool enemyClose = false;
            if (ghostAlive) {
                glm::vec3 toGhost = glm::normalize(ghostPosition - camera.position);
                float ghostDot = glm::dot(toGhost, camera.front);
                float ghostDist = glm::length(ghostPosition - camera.position);
                if (ghostDot > 0.85f && ghostDist < 60.0f) {
                    ghostAlive = false;
                    ghostRespawnTimer = 5.0f;
                    playerScore += 5;
                    audio.updateSource(dyingSrc, ghostPosition);
                    audio.playSource(dyingSrc);
                }
            }
            for (auto& enemy : enemies) {
                if (!enemy.alive) continue;
                float dist = glm::length(enemy.position - camera.position);
                if (dist < 8.0f) {
                    enemyClose = true;
                    break;
                }
            }
            if (enemyClose) {
                damageTimer += delta;
                if (damageTimer >= 2.0f) {
                    damageTimer = 0.0f;
                    playerHealth--;
                    redFlashTimer = 0.5f;
                    if (playerHealth <= 0) {
                        playerHealth = 0;
                        gameOver = true;
                    }
                }
            } else {
                damageTimer = 0.0f;
            }
            if (redFlashTimer > 0.0f)
                redFlashTimer -= delta;
        }

        // Update audio
        audio.updateListener(camera.position, camera.front, camera.up);
        for (int i = 0; i < (int)enemies.size(); i++)
            audio.updateSource(enemySources[i], enemies[i].position);

        glClearColor(0.05f, 0.05f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        // Feed frame to raster thread every 10 frames
        rasterFrameCounter++;
        if (rasterFrameCounter % 10 == 0) {
            std::vector<uint8_t> small(rasterThread.width * rasterThread.height * 3);
            glReadPixels(0, 0, rasterThread.width, rasterThread.height,
                        GL_RGB, GL_UNSIGNED_BYTE, small.data());
            rasterThread.pushFrame(small);
        }
        rasterThread.uploadToGPU();

        // Shoot
        if (shoot && !gameOver) {
            shoot = false;
            audio.updateSource(gunshotSrc, camera.position);
            audio.playSource(gunshotSrc);

            // Check if any enemy is in crosshair
            for (auto& enemy : enemies) {
                if (!enemy.alive) continue;
                glm::vec3 toEnemy = glm::normalize(enemy.position - camera.position);
                float dot = glm::dot(toEnemy, camera.front);
                float dist = glm::length(enemy.position - camera.position);
                if (dot > 0.85f && dist < 60.0f) {
                    enemy.alive = false;
                    audio.updateSource(dyingSrc, enemy.position);
                    audio.playSource(dyingSrc);
                    playerScore += enemy.level;

                // Spawn 1 stronger enemy at random position
                    float randX = (float)(rand() % 200) - 100.0f;
                    float randZ = (float)(rand() % 200) - 100.0f;
                    glm::vec3 spawnPos = glm::vec3(randX, 0.0f, randZ);
                    float newSpeed = enemy.speed + 0.5f;
                    int newLevel = enemy.level + 1;
                    enemies.push_back(Enemy(spawnPos, newSpeed, newLevel));

                    // Add audio source for new enemy
                    ALuint src1 = audio.createSource(enemyBuf, true, 0.6f);
                    enemySources.push_back(src1);
                    audio.playSource(src1);
                    break;
                }
            }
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
        glm::mat4 projection = glm::perspective(glm::radians(camera.fov),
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
        shader.setVec3("ambientColor", glm::vec3(1.0f, 1.0f, 1.0f));
        shader.setFloat("ambientStrength", 0.3f);
        shader.setVec3("lightDir", lightDir);
        shader.setVec3("lightColor", lightColor);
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
        modelShader.setFloat("alpha", 1.0f);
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

// Ghost movement
        if (!gameOver && ghostAlive) {
            ghostWanderTimer += delta;
            if (ghostWanderTimer > 3.0f) {
                ghostWanderTimer = 0.0f;
                float randAngle = (float)(rand() % 360);
                ghostDirection = glm::vec3(sin(glm::radians(randAngle)), 0.0f, cos(glm::radians(randAngle)));
            }
            ghostPosition.x += ghostDirection.x * 3.0f * delta;
            ghostPosition.z += ghostDirection.z * 3.0f * delta;
            if (ghostPosition.x < -128.0f) ghostDirection.x = 1.0f;
            if (ghostPosition.x >  128.0f) ghostDirection.x = -1.0f;
            if (ghostPosition.z < -128.0f) ghostDirection.z = 1.0f;
            if (ghostPosition.z >  128.0f) ghostDirection.z = -1.0f;
            ghostPosition.y = terrain.getHeightAt(ghostPosition.x, ghostPosition.z);
            ghostAngle += delta * 50.0f;
            float ghostDist = glm::length(ghostPosition - camera.position);
            if (ghostDist < 5.0f) {
                ghostDamageTimer += delta;
                if (ghostDamageTimer >= 1.0f) {
                    ghostDamageTimer = 0.0f;
                    playerHealth--;
                    redFlashTimer = 0.5f;
                    if (playerHealth <= 0) {
                        playerHealth = 0;
                        gameOver = true;
                    }
                }
            } else {
                ghostDamageTimer = 0.0f;
            }
        }

        // Ghost respawn
        if (!ghostAlive) {
            ghostRespawnTimer -= delta;
            if (ghostRespawnTimer <= 0.0f) {
                ghostAlive = true;
                ghostPosition = glm::vec3(
                    (float)(rand() % 200) - 100.0f,
                    0.0f,
                    (float)(rand() % 200) - 100.0f
                );
            }
        }

        // Draw transparent ghost
        if (ghostAlive) {
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            glDepthMask(GL_FALSE);
            modelShader.setFloat("alpha", 0.4f);
            modelShader.setVec3("objectColor", glm::vec3(0.3f, 0.6f, 1.0f));
            glm::mat4 ghostMat = glm::mat4(1.0f);
            ghostMat = glm::translate(ghostMat, ghostPosition);
            ghostMat = glm::rotate(ghostMat, glm::radians(ghostAngle), glm::vec3(0.0f, 1.0f, 0.0f));
            ghostMat = glm::rotate(ghostMat, glm::radians(-90.0f), glm::vec3(1.0f, 0.0f, 0.0f));
            ghostMat = glm::scale(ghostMat, glm::vec3(0.65f));
            modelShader.setMat4("model", ghostMat);
            characterModel.draw();
            glDepthMask(GL_TRUE);
            glDisable(GL_BLEND);
            modelShader.setFloat("alpha", 1.0f);
        }

        // Draw enemies
        modelShader.setVec3("objectColor", glm::vec3(0.8f, 0.3f, 0.3f));
        for (auto& enemy : enemies) {
            if (!enemy.alive) continue;
            if (!gameOver) {
                float h = terrain.getHeightAt(enemy.position.x, enemy.position.z);
                enemy.update(camera.position, delta, h);
            }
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
        int alive = 0;
        for (auto& e : enemies) if (e.alive) alive++;
        ImGui::Text("Enemies alive: %d / %d", alive, (int)enemies.size());
        ImGui::Text("Health: %d / 10", playerHealth);
        ImGui::Text("Score: %d", playerScore);
        if (ImGui::Checkbox("VSync", &vsyncEnabled))
            glfwSwapInterval(vsyncEnabled ? 1 : 0);
        if (ImGui::Checkbox("MSAA", &msaaEnabled)) {
            if (msaaEnabled) glEnable(GL_MULTISAMPLE);
            else glDisable(GL_MULTISAMPLE);
        }
        // Crosshair
        ImVec2 center(ImGui::GetIO().DisplaySize.x * 0.5f, ImGui::GetIO().DisplaySize.y * 0.5f);
        ImGui::GetForegroundDrawList()->AddLine(ImVec2(center.x - 10, center.y), ImVec2(center.x + 10, center.y), IM_COL32(255, 255, 255, 255), 2.0f);
        ImGui::GetForegroundDrawList()->AddLine(ImVec2(center.x, center.y - 10), ImVec2(center.x, center.y + 10), IM_COL32(255, 255, 255, 255), 2.0f);
        ImGui::End();
                // Picture-in-picture raster output
        ImGui::SetNextWindowPos(ImVec2(10, ImGui::GetIO().DisplaySize.y - 140), ImGuiCond_Always);
        ImGui::SetNextWindowSize(ImVec2(170, 130), ImGuiCond_Always);
        ImGui::Begin("Raster", nullptr, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove);
        ImGui::Text("Grayscale filter");
        ImGui::Image((ImTextureID)(intptr_t)rasterThread.textureID, ImVec2(160, 90));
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
        // Red flash overlay when taking damage
        if (redFlashTimer > 0.0f) {
            float alpha = redFlashTimer * 1.5f;
            if (alpha > 0.6f) alpha = 0.6f;
            ImGui::SetNextWindowPos(ImVec2(0, 0), ImGuiCond_Always);
            ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize, ImGuiCond_Always);
            ImGui::SetNextWindowBgAlpha(alpha);
            ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(1.0f, 0.0f, 0.0f, alpha));
            ImGui::Begin("##redflash", nullptr,
                ImGuiWindowFlags_NoDecoration |
                ImGuiWindowFlags_NoInputs |
                ImGuiWindowFlags_NoMove |
                ImGuiWindowFlags_NoNav |
                ImGuiWindowFlags_NoBringToFrontOnFocus);
            ImGui::End();
            ImGui::PopStyleColor();
        }

        // Game over screen
        if (gameOver) {
            ImGui::SetNextWindowPos(ImVec2(ImGui::GetIO().DisplaySize.x * 0.5f - 150, ImGui::GetIO().DisplaySize.y * 0.5f - 50), ImGuiCond_Always);
            ImGui::SetNextWindowSize(ImVec2(300, 100), ImGuiCond_Always);
            ImGui::Begin("##gameover", nullptr,
                ImGuiWindowFlags_NoDecoration |
                ImGuiWindowFlags_NoInputs |
                ImGuiWindowFlags_NoMove);
            ImGui::SetWindowFontScale(2.0f);
            ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f), "  GAME OVER!");
            ImGui::SetWindowFontScale(1.0f);
            ImGui::Text("  Score: %d", playerScore);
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
#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

class Camera {
public:
    glm::vec3 position;
    glm::vec3 front;
    glm::vec3 up;

    float yaw   = -90.0f;
    float pitch =   0.0f;
    float speed =   5.0f;
    float sensitivity = 0.1f;
    float fov   = 45.0f; 

    Camera(glm::vec3 startPos) {
        position = startPos;
        front = glm::vec3(0.0f, 0.0f, -1.0f);
        up    = glm::vec3(0.0f, 1.0f,  0.0f);
    }

    glm::mat4 getViewMatrix() {
        return glm::lookAt(position, position + front, up);
    }

    void processKeyboard(bool w, bool s, bool a, bool d, float delta) {
        float velocity = speed * delta;
        if (w) position += front * velocity;
        if (s) position -= front * velocity;
        if (a) position -= glm::normalize(glm::cross(front, up)) * velocity;
        if (d) position += glm::normalize(glm::cross(front, up)) * velocity;
    }

    void processMouse(float xOffset, float yOffset) {
        xOffset *= sensitivity;
        yOffset *= sensitivity;

        yaw   += xOffset;
        pitch += yOffset;

        if (pitch >  89.0f) pitch =  89.0f;
        if (pitch < -89.0f) pitch = -89.0f;

        glm::vec3 direction;
        direction.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
        direction.y = sin(glm::radians(pitch));
        direction.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
        front = glm::normalize(direction);
    }
};
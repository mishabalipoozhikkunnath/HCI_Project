#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

class Enemy {
public:
    glm::vec3 position;
    float speed;
    float angle; // facing direction
    bool alive = true;

    int level = 1;
    Enemy(glm::vec3 startPos, float speed = 2.0f, int level = 1) {
        position = startPos;
        this->speed = speed;
        this->level = level;
        angle = 0.0f;
    }

    void update(const glm::vec3& playerPos, float delta, float terrainHeight) {
        // Move toward player on XZ plane
        glm::vec3 dir = playerPos - position;
        dir.y = 0.0f;

        float dist = glm::length(dir);
        if (dist > 8.0f) { // stop when close enough
            dir = glm::normalize(dir);
            position.x += dir.x * speed * delta;
            position.z += dir.z * speed * delta;

            // Face player
            angle = glm::degrees(atan2(dir.x, dir.z));
        }

        // Follow terrain height
        position.y = terrainHeight;
    }

    glm::mat4 getModelMatrix() const {
        glm::mat4 m = glm::mat4(1.0f);
        m = glm::translate(m, position);
        m = glm::rotate(m, glm::radians(angle), glm::vec3(0.0f, 1.0f, 0.0f));
        m = glm::rotate(m, glm::radians(-90.0f), glm::vec3(1.0f, 0.0f, 0.0f));
        m = glm::scale(m, glm::vec3(0.65f));
        return m;
    }
};
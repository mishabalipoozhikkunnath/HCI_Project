#pragma once
#include <glad/glad.h>
#include <glm/glm.hpp>
#include "stb_image.h"
#include <vector>
#include <string>
#include <iostream>

class Terrain {
public:
    unsigned int VAO, VBO, EBO;
    int vertexCount;
    int indexCount;
    int width, height;
    std::vector<float> heightData;

    float worldScale = 1.0f;  // horizontal scale
    float heightScale = 40.0f; // vertical scale

    Terrain(const std::string& heightmapPath) {
        int channels;
        unsigned char* data = stbi_load(heightmapPath.c_str(), &width, &height, &channels, 1);
        if (!data) {
            std::cerr << "Failed to load heightmap: " << heightmapPath << std::endl;
            return;
        }

        // Store normalized height values
        heightData.resize(width * height);
        for (int i = 0; i < width * height; i++)
            heightData[i] = data[i] / 255.0f;

        stbi_image_free(data);

        generateMesh();
    }

    float getHeight(int x, int z) const {
        x = glm::clamp(x, 0, width  - 1);
        z = glm::clamp(z, 0, height - 1);
        return heightData[z * width + x] * heightScale;
    }

    // Get interpolated height at world position
    float getHeightAt(float worldX, float worldZ) const {
        float terrainX = worldX / worldScale + width  * 0.5f;
        float terrainZ = worldZ / worldScale + height * 0.5f;

        int x0 = (int)terrainX, z0 = (int)terrainZ;
        float fx = terrainX - x0, fz = terrainZ - z0;

        float h00 = getHeight(x0,     z0);
        float h10 = getHeight(x0 + 1, z0);
        float h01 = getHeight(x0,     z0 + 1);
        float h11 = getHeight(x0 + 1, z0 + 1);

        return glm::mix(glm::mix(h00, h10, fx),
                        glm::mix(h01, h11, fx), fz);
    }

    void draw() {
        glBindVertexArray(VAO);
        glDrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, 0);
        glBindVertexArray(0);
    }

private:
    void generateMesh() {
        std::vector<float> vertices;
        std::vector<unsigned int> indices;

        float offsetX = width  * worldScale * 0.5f;
        float offsetZ = height * worldScale * 0.5f;

        for (int z = 0; z < height; z++) {
            for (int x = 0; x < width; x++) {
                float px = x * worldScale - offsetX;
                float py = getHeight(x, z);
                float pz = z * worldScale - offsetZ;

                // Normalized height for color mapping in shader
                float normalizedHeight = heightData[z * width + x];

                // UV coordinates
                float u = (float)x / (width  - 1);
                float v = (float)z / (height - 1);

                vertices.push_back(px);
                vertices.push_back(py);
                vertices.push_back(pz);
                vertices.push_back(normalizedHeight); // used for height-based coloring
                vertices.push_back(u);
                vertices.push_back(v);
            }
        }

        for (int z = 0; z < height - 1; z++) {
            for (int x = 0; x < width - 1; x++) {
                unsigned int tl = z * width + x;
                unsigned int tr = tl + 1;
                unsigned int bl = tl + width;
                unsigned int br = bl + 1;

                indices.push_back(tl);
                indices.push_back(bl);
                indices.push_back(tr);
                indices.push_back(tr);
                indices.push_back(bl);
                indices.push_back(br);
            }
        }

        indexCount = indices.size();

        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);
        glGenBuffers(1, &EBO);

        glBindVertexArray(VAO);

        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

        // Position
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);

        // Normalized height
        glVertexAttribPointer(1, 1, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
        glEnableVertexAttribArray(1);

        // UV
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(4 * sizeof(float)));
        glEnableVertexAttribArray(2);

        glBindVertexArray(0);
    }
};
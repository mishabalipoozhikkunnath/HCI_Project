cmake_minimum_required(VERSION 3.20)
project(HCI_Project)

set(CMAKE_PREFIX_PATH "/opt/homebrew" ${CMAKE_PREFIX_PATH})

set(CMAKE_CXX_STANDARD 17)

find_package(glfw3 REQUIRED)
find_package(glm REQUIRED)
find_package(assimp REQUIRED)
find_package(OpenAL REQUIRED)

add_executable(${PROJECT_NAME}
        main.cpp
        glad/src/glad.c
        imgui/imgui.cpp
        imgui/imgui_draw.cpp
        imgui/imgui_tables.cpp
        imgui/imgui_widgets.cpp
        imgui/backends/imgui_impl_glfw.cpp
        imgui/backends/imgui_impl_opengl3.cpp
        Camera.h
        Shader.h
        stb_image.h
        stb_image.cpp
        Terrain.cpp
        Terrain.h
        Texture.cpp
        Texture.h
        Model.cpp
        Model.h
        Enemy.cpp
        Enemy.h
        ScreenshotThread.cpp
        ScreenshotThread.h
        Audio.cpp
        Audio.h
)

target_include_directories(${PROJECT_NAME} PRIVATE
        glad/include
        imgui
        imgui/backends
)

target_include_directories(${PROJECT_NAME} PRIVATE
        glad/include
        imgui
)

target_link_libraries(${PROJECT_NAME}
        glfw
        glm::glm
        assimp::assimp
        OpenAL::OpenAL
        "-framework Cocoa"
        "-framework IOKit"
        "-framework CoreVideo"
        "-framework OpenGL"
)
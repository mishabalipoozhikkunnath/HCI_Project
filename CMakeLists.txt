cmake_minimum_required(VERSION 3.20)
project(HCI_Project)

set(CMAKE_CXX_STANDARD 17)

if(APPLE)
    set(CMAKE_PREFIX_PATH "/opt/homebrew" ${CMAKE_PREFIX_PATH})
else()
    set(CMAKE_PREFIX_PATH "C:/vcpkg/installed/x64-windows" ${CMAKE_PREFIX_PATH})
endif()

find_package(glfw3 REQUIRED)
find_package(glm REQUIRED)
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
        RasterThread.h
)

target_include_directories(${PROJECT_NAME} PRIVATE
        glad/include
        imgui
        imgui/backends
)

if(APPLE)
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
else()
    target_include_directories(${PROJECT_NAME} PRIVATE
        C:/vcpkg/installed/x64-windows/include
        C:/vcpkg/installed/x64-mingw-dynamic/include
    )
    target_link_libraries(${PROJECT_NAME}
        glfw
        glm::glm
        OpenAL::OpenAL
        opengl32
        C:/vcpkg/installed/x64-mingw-dynamic/lib/libassimp.dll.a
    )
endif()
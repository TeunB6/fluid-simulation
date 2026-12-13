#pragma once
#include <memory>
#include <vector>
#include <grid-fluid/grid.hpp>
struct GLFWwindow;

enum class DrawMode { Points, Triangles };

struct InputState {
    bool isLeftMouseDown = false;
    double lastX = 0.0, lastY = 0.0;
};

class Renderer{

public:
    Renderer(int width, int height, const char* title);
    ~Renderer();
    Renderer(const Renderer&) = delete; // don't allow copies

    bool shouldClose() const;
    void beginFrame();
    void endFrame();

    // draws the density field (or velocity when toggled with V: +x red, +y blue) as a texture
    void draw(const Grid& grid);
    void toggleDrawVelField() { m_showVelField = !m_showVelField; };
    void setCamera(float cx, float cy, float cz, float scale);

private:
    GLFWwindow* m_window = nullptr;

    bool m_showVelField = false; // false: density, true: velocity (u -> red, v -> blue)
    int m_width = 0;
    int m_height = 0;

    // OpenGL
    unsigned int m_tex = 0;    // density, GL_R32F
    unsigned int m_velTex = 0; // velocity (u, v), GL_RG32F
    int m_texW = 0;
    int m_texH = 0;
    std::vector<float> m_scratch; // CPU buffer for interleaved (u, v)
    unsigned int vao = 0;
    unsigned int shaderProgram = 0;
};

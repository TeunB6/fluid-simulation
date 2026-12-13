#pragma once
#include <vector>
#include <memory>
#include <cstddef>
#include <grid-fluid/grid.hpp>

enum class BoundaryCondition {
    CYCLIC,
    REFLECTIVE,
    OPEN,
};

class Simulator {
public:
    static constexpr float GRAVITY = 9.81f; // gravity constant
    static constexpr int NUM_ITERATIONS = 20; // number of iterations for Gauss-Seidel solver
    static constexpr float TIME_STEP = 0.01f; // default time step for simulation
    
    Simulator(const Grid& initial, BoundaryCondition bc = BoundaryCondition::REFLECTIVE);
    ~Simulator() = default;

    void step(float dt = TIME_STEP);
    const Grid& data();

private:
    std::unique_ptr<Grid> m_grid;
    std::size_t m_width;
    std::size_t m_height;
    BoundaryCondition m_bc;
    

    void step_velocity(float dt);
    void step_density(float dt);

    void source_density(float dt);

    // Gauss-Seidel diffusion of *src into *dst with the given diffusion rate
    void diffuse(std::vector<float>* dst, const std::vector<float>* src, float rate, float dt, size_t type);
    // Semi-Lagrangian advection of *src into *dst along the grid's velocity field.
    void advect(std::vector<float>* dst, const std::vector<float>* src, float dt, size_t type);
    
    // type: 0 = scalar, 1 = horizontal velocity, 2 = vertical velocity (see set_bounds)
    void set_bounds(std::vector<float>* field, size_t type);

    // inverse mass density of a cell: 1 / (1 + contrast * density), floored so light fluid stays finite
    float beta(std::size_t x, std::size_t y) const;

    void add_forces(float dt);
    void compute_divergence();
    void solve_pressure();
    void project();
};
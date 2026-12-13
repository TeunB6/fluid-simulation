#pragma once
#include <vector>
#include <cstdint>

class Grid {
public:
    Grid(std::size_t width, std::size_t height, float density, float viscosity, float diffusion);
    ~Grid() = default;

    // main data getters (read-only: main buffers are only updated by swapping with their _new buffer)
    const std::vector<float>& u() const;
    const std::vector<float>& v() const;
    const std::vector<float>& p() const;
    const std::vector<float>& div() const;
    const std::vector<float>& density() const;
    std::vector<std::uint8_t>& obstacle();
    const std::vector<std::uint8_t>& obstacle() const;

    // external force inputs (per cell, applied by Simulator::add_forces); not double-buffered
    std::vector<float>& forceX();
    const std::vector<float>& forceX() const;
    std::vector<float>& forceY();
    const std::vector<float>& forceY() const;

    // density source term (per cell, applied by Simulator::source_density); not double-buffered
    std::vector<float>& source();
    const std::vector<float>& source() const;

    // _new buffer getters
    std::vector<float>& u_new();
    const std::vector<float>& u_new() const;
    std::vector<float>& v_new();
    const std::vector<float>& v_new() const;
    std::vector<float>& p_new();
    const std::vector<float>& p_new() const;
    std::vector<float>& div_new();
    const std::vector<float>& div_new() const;
    std::vector<float>& density_new();
    const std::vector<float>& density_new() const;

    // dimensions and indexing
    std::size_t width() const;
    std::size_t height() const;
    std::size_t idx(std::size_t x, std::size_t y) const; // row-major: y * width + x

    // setup-time helper for seeding the initial state
    void add_density(std::size_t x, std::size_t y, float amount);
    void add_obstacle(std::size_t x, std::size_t y);
    void add_force(std::size_t x, std::size_t y, float fx, float fy);
    void add_source(std::size_t x, std::size_t y, float amount);

    float viscosity() const;
    float diffusion() const;

    // swap main buffers with their _new counterparts
    void swap();
    void swap_velocities();
    void swap_density();
    void swap_pressure();
    void swap_divergence();

private:
    std::size_t m_width;
    std::size_t m_height;

    std::vector<float> m_forceX; // external forces in x-direction
    std::vector<float> m_forceY; // external forces in y-direction

    float m_viscosity;
    float m_diffusion;

    std::vector<float> m_u; // horizontal velocity
    std::vector<float> m_v; // vertical velocity

    std::vector<float> m_p; // pressure
    std::vector<float> m_div; // divergence
    std::vector<float> m_density; // advected density (smoke/dye)
    std::vector<float> m_source; // source term for density

    std::vector<std::uint8_t> m_obstacle; // obstacle mask

    // new buffers
    std::vector<float> m_u_new;
    std::vector<float> m_v_new;

    std::vector<float> m_p_new;
    std::vector<float> m_div_new;
    std::vector<float> m_density_new;
};
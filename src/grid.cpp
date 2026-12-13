#include <grid-fluid/grid.hpp>
#include <cstdint>

Grid::Grid(std::size_t width, std::size_t height, float density, float viscosity, float diffusion, float densityContrast)
    : m_width(width), m_height(height),
      m_forceX(width * height, 0.0f), m_forceY(width * height, 0.0f),
      m_u(width * height, 0.0f), m_v(width * height, 0.0f),
      m_p(width * height, 0.0f), m_div(width * height, 0.0f),
      m_density(width * height, density), m_obstacle(width * height, 0),
      m_u_new(width * height, 0.0f), m_v_new(width * height, 0.0f),
      m_p_new(width * height, 0.0f), m_div_new(width * height, 0.0f),
      m_density_new(width * height, density), m_viscosity(viscosity), m_diffusion(diffusion), m_densityContrast(densityContrast),
      m_source(width * height, 0.0f)
    {
    }

// main data getters

void Grid::add_density(std::size_t x, std::size_t y, float amount) { m_density[idx(x, y)] += amount; }
void Grid::add_obstacle(std::size_t x, std::size_t y) { m_obstacle[idx(x, y)] = 1; }
void Grid::add_force(std::size_t x, std::size_t y, float fx, float fy) {
    m_forceX[idx(x, y)] += fx;
    m_forceY[idx(x, y)] += fy;
}
void Grid::add_source(std::size_t x, std::size_t y, float amount) { m_source[idx(x, y)] += amount; }


// _new buffer getters

// dimensions and indexing

// swap main buffers with their _new counterparts
void Grid::swap() {
    m_u.swap(m_u_new);
    m_v.swap(m_v_new);
    m_p.swap(m_p_new);
    m_div.swap(m_div_new);
    m_density.swap(m_density_new);
}

void Grid::swap_velocities() {
    m_u.swap(m_u_new);
    m_v.swap(m_v_new);
}

void Grid::swap_density() {
    m_density.swap(m_density_new);
}

void Grid::swap_pressure() {
    m_p.swap(m_p_new);
}

void Grid::swap_divergence() {
    m_div.swap(m_div_new);
}

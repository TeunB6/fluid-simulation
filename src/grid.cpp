#include <grid-fluid/grid.hpp>
#include <cstdint>

Grid::Grid(std::size_t width, std::size_t height, float density, float viscosity, float diffusion)
    : m_width(width), m_height(height),
      m_forceX(width * height, 0.0f), m_forceY(width * height, 0.0f),
      m_u(width * height, 0.0f), m_v(width * height, 0.0f),
      m_p(width * height, 0.0f), m_div(width * height, 0.0f),
      m_density(width * height, density), m_obstacle(width * height, 0),
      m_u_new(width * height, 0.0f), m_v_new(width * height, 0.0f),
      m_p_new(width * height, 0.0f), m_div_new(width * height, 0.0f),
      m_density_new(width * height, density), m_viscosity(viscosity), m_diffusion(diffusion), 
      m_source(width * height, 0.0f)
    {
        // initialize border cells as obstacles
        for (std::size_t x = 0; x < width; ++x) {
            m_obstacle[idx(x, 0)] = 1; // top row
            m_obstacle[idx(x, height - 1)] = 1; // bottom row
        }
        for (std::size_t y = 0; y < height; ++y) {
            m_obstacle[idx(0, y)] = 1; // left column
            m_obstacle[idx(width - 1, y)] = 1; // right column
        }
    }

// main data getters
const std::vector<float>& Grid::u() const { return m_u; }
const std::vector<float>& Grid::v() const { return m_v; }
const std::vector<float>& Grid::p() const { return m_p; }
const std::vector<float>& Grid::div() const { return m_div; }
const std::vector<float>& Grid::density() const { return m_density; }
std::vector<std::uint8_t>& Grid::obstacle() { return m_obstacle; }
std::vector<float>& Grid::forceX() { return m_forceX; }
const std::vector<float>& Grid::forceX() const { return m_forceX; }
std::vector<float>& Grid::forceY() { return m_forceY; }
const std::vector<float>& Grid::forceY() const { return m_forceY; }
const std::vector<std::uint8_t>& Grid::obstacle() const { return m_obstacle; }
const std::vector<float>& Grid::source() const { return m_source; }
std::vector<float>& Grid::source() { return m_source; }

void Grid::add_density(std::size_t x, std::size_t y, float amount) { m_density[idx(x, y)] += amount; }
void Grid::add_obstacle(std::size_t x, std::size_t y) { m_obstacle[idx(x, y)] = 1; }
void Grid::add_force(std::size_t x, std::size_t y, float fx, float fy) {
    m_forceX[idx(x, y)] += fx;
    m_forceY[idx(x, y)] += fy;
}
void Grid::add_source(std::size_t x, std::size_t y, float amount) { m_source[idx(x, y)] += amount; }

float Grid::viscosity() const { return m_viscosity; }
float Grid::diffusion() const { return m_diffusion; }

// _new buffer getters
std::vector<float>& Grid::u_new() { return m_u_new; }
const std::vector<float>& Grid::u_new() const { return m_u_new; }
std::vector<float>& Grid::v_new() { return m_v_new; }
const std::vector<float>& Grid::v_new() const { return m_v_new; }
std::vector<float>& Grid::p_new() { return m_p_new; }
const std::vector<float>& Grid::p_new() const { return m_p_new; }
std::vector<float>& Grid::div_new() { return m_div_new; }
const std::vector<float>& Grid::div_new() const { return m_div_new; }
std::vector<float>& Grid::density_new() { return m_density_new; }
const std::vector<float>& Grid::density_new() const { return m_density_new; }

// dimensions and indexing
std::size_t Grid::width() const { return m_width; }
std::size_t Grid::height() const { return m_height; }
std::size_t Grid::idx(std::size_t x, std::size_t y) const { return y * m_width + x; }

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

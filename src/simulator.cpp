#include <grid-fluid/simulator.hpp>
#include <grid-fluid/profiler.hpp>
#include <grid-fluid/grid.hpp>
#include <omp.h>
#include <algorithm>
#include <stdexcept>

Simulator::Simulator(const Grid& initial, BoundaryCondition bc)
    : m_grid(std::make_unique<Grid>(initial)),
      m_width(initial.width()),
      m_height(initial.height()),
      m_bc(bc)
{ 
}

const Grid& Simulator::data() {
    return *m_grid;
}

void Simulator::step(float dt) {
    PROFILE_SCOPE("Simulator::step");
    // perform simulation steps
    add_forces(dt);
    m_grid->swap_velocities(); // forces were written into u_new/v_new
    step_velocity(dt);
    step_density(dt);
}

void Simulator::step_velocity(float dt) {
    PROFILE_SCOPE("Simulator::step_velocity");
    diffuse(&m_grid->u_new(), &m_grid->u(), m_grid->viscosity(), dt, 1);
    diffuse(&m_grid->v_new(), &m_grid->v(), m_grid->viscosity(), dt, 2);
    m_grid->swap_velocities();
    project();
    advect(&m_grid->u_new(), &m_grid->u(), dt, 1);
    advect(&m_grid->v_new(), &m_grid->v(), dt, 2);
    m_grid->swap_velocities();
    project();
}

void Simulator::step_density(float dt) {
    PROFILE_SCOPE("Simulator::step_density");
    source_density(dt);
    diffuse(&m_grid->density_new(), &m_grid->density(), m_grid->diffusion(), dt, 0);
    m_grid->swap_density();
    advect(&m_grid->density_new(), &m_grid->density(), dt, 0);
    m_grid->swap_density();
}

void Simulator::source_density(float dt) {
    PROFILE_SCOPE("Simulator::source_density");
    const auto& density = m_grid->density();
    auto& density_new = m_grid->density_new();
    const auto& source = m_grid->source();
    #pragma omp parallel for schedule(static)
    for (std::size_t i = 0; i < density.size(); ++i) {
        density_new[i] = density[i] + source[i] * dt;
    }
    m_grid->swap_density(); 
}

void Simulator::diffuse(std::vector<float>* dst, const std::vector<float>* src, float rate, float dt, size_t type) { // gauss-seidel relaxation method
    PROFILE_SCOPE("Simulator::diffuse");
    const float a = dt * rate
                   * m_width * m_height;
    for (size_t k = 0; k < NUM_ITERATIONS; ++k) {
        for (size_t i = 1; i < m_height - 1; ++i) {
            for (size_t j = 1; j < m_width - 1; ++j) {
                const size_t index = m_grid->idx(j, i);

                const size_t top    = m_grid->idx(j, i - 1);
                const size_t bottom = m_grid->idx(j, i + 1);
                const size_t left   = m_grid->idx(j - 1, i);
                const size_t right  = m_grid->idx(j + 1, i);

                (*dst)[index] =
                    ((*src)[index]
                     + a * ((*dst)[top]
                            + (*dst)[bottom]
                            + (*dst)[left]
                            + (*dst)[right]))
                    / (1.0f + 4.0f * a);
            }
        }
        set_bounds(dst, type);
    }
}


void Simulator::advect(std::vector<float>* dst, const std::vector<float>* src, float dt, size_t type) {
    PROFILE_SCOPE("Simulator::advect");
    #pragma omp parallel for collapse(2) schedule(static)
    for (size_t i = 0; i < m_height; i++)
    {
        for (size_t j = 0; j < m_width; j++)
        {
            float vx = m_grid->u()[m_grid->idx(j, i)];
            float vy = m_grid->v()[m_grid->idx(j, i)];
            
            // backtrace the position of the particle
            float x = j - dt * vx;
            float y = i - dt * vy;

            // clamp to grid boundaries
            x = std::max(0.0f, std::min(x, static_cast<float>(m_width - 1)));
            y = std::max(0.0f, std::min(y, static_cast<float>(m_height - 1)));

            // get the integer and fractional parts (x0 + 1 / y0 + 1 must stay in range)
            int x0 = std::min(static_cast<int>(x), static_cast<int>(m_width) - 2);
            int y0 = std::min(static_cast<int>(y), static_cast<int>(m_height) - 2);
   
            float s1 = x-x0;
            float s0 = 1-s1;
            float t1 = y-y0;
            float t0 = 1-t1;

            // bilinear interpolation
            (*dst)[m_grid->idx(j, i)] =
                s0 * (t0 * (*src)[m_grid->idx(x0, y0)] + t1 * (*src)[m_grid->idx(x0, y0 + 1)]) +
                s1 * (t0 * (*src)[m_grid->idx(x0 + 1, y0)] + t1 * (*src)[m_grid->idx(x0 + 1, y0 + 1)]);

        }        
    }
    set_bounds(dst, type);
}

float Simulator::beta(std::size_t x, std::size_t y) const {
    const float rho = 1.0f + m_grid->densityContrast() * m_grid->density()[m_grid->idx(x, y)];
    return 1.0f / std::max(rho, 0.1f);
}

void Simulator::add_forces(float dt) {
    PROFILE_SCOPE("Simulator::add_forces");
    const float gravity = (m_grid->densityContrast() != 0.0f) ? GRAVITY : 0.0f;
    const auto& fx = m_grid->forceX();
    const auto& fy = m_grid->forceY();
    #pragma omp parallel for collapse(2) schedule(static)
    for (std::size_t y = 0; y < m_height; ++y) {
        for (std::size_t x = 0; x < m_width; ++x) {
            std::size_t index = m_grid->idx(x, y);
            if (m_grid->obstacle()[index] == 0) {
                m_grid->u_new()[index] += dt * fx[index];
                m_grid->v_new()[index] += dt * (fy[index] - gravity);
            }
        }
    }
}

void Simulator::compute_divergence() {
    PROFILE_SCOPE("Simulator::compute_divergence");
    auto& u = m_grid->u(); auto& v = m_grid->v(); auto& div = m_grid->div_new();
    #pragma omp parallel for collapse(2) schedule(static)
    for (std::size_t y = 1; y < m_height - 1; ++y) {
        for (std::size_t x = 1; x < m_width - 1; ++x) {
            std::size_t index = m_grid->idx(x, y);
            if (m_grid->obstacle()[index] == 0) {
                float du_dx = (u[m_grid->idx(x + 1, y)] - u[m_grid->idx(x - 1, y)]) * 0.5f;
                float dv_dy = (v[m_grid->idx(x, y + 1)] - v[m_grid->idx(x, y - 1)]) * 0.5f;
                div[index] = du_dx + dv_dy;
            } else {
                div[index] = 0.0f; // obstacle cells have zero divergence
            }
        }
    }
    set_bounds(&div, 0);
    m_grid->swap_divergence();
}

void Simulator::solve_pressure() {
    PROFILE_SCOPE("Simulator::solve_pressure");
    auto& p0 = m_grid->p(); auto& div = m_grid->div();
    auto& p = m_grid->p_new();
    #pragma omp parallel 
    for (std::size_t k = 0; k < NUM_ITERATIONS; ++k) {
        #pragma omp for collapse(2) schedule(static)
        for (std::size_t y = 1; y < m_height - 1; ++y) {
            for (std::size_t x = 1; x < m_width - 1; ++x) {
                std::size_t index = m_grid->idx(x, y);
                if (m_grid->obstacle()[index] == 0) {
                    float bR = beta(x + 1, y), bL = beta(x - 1, y), bU = beta(x, y + 1), bD = beta(x, y - 1);
                    float p_sum = bR * p0[m_grid->idx(x + 1, y)] + bL * p0[m_grid->idx(x - 1, y)]
                            + bU * p0[m_grid->idx(x, y + 1)] + bD * p0[m_grid->idx(x, y - 1)];
                    p[index] = (p_sum - div[index]) / (bR + bL + bU + bD);
                } else {
                    p[index] = 0.0f; // obstacle cells have zero pressure
                }
            }
        }
        #pragma omp single 
        {
            set_bounds(&p, 0); // p is p_new: fix its borders before it becomes the main buffer
            m_grid->swap_pressure();
        }
    }
}

// type 0 = scalar, type 1 = horizontal, type 2 = vertical 
void Simulator::set_bounds(std::vector<float>* field, size_t type) {
    PROFILE_SCOPE("Simulator::set_bounds");
    if (type > 2) throw std::invalid_argument("Invalid type for set_bounds. Must be 0, 1, or 2.");
    if (m_bc == BoundaryCondition::REFLECTIVE) {
        for (std::size_t x = 1; x < m_width - 1; ++x) {
            (*field)[m_grid->idx(x, 0)] = (*field)[m_grid->idx(x, 1)] * (type == 2 ? -1 : 1);
            (*field)[m_grid->idx(x, m_height - 1)] = (*field)[m_grid->idx(x, m_height - 2)] * (type == 2 ? -1 : 1);
        }
        for (std::size_t y = 1; y < m_height - 1; ++y) {
            (*field)[m_grid->idx(0, y)] = (*field)[m_grid->idx(1, y)] * (type == 1 ? -1 : 1);
            (*field)[m_grid->idx(m_width - 1, y)] = (*field)[m_grid->idx(m_width - 2, y)] * (type == 1 ? -1 : 1);
        }
    } else if (m_bc == BoundaryCondition::CYCLIC) {
        for (std::size_t x = 0; x < m_width; ++x) {
            (*field)[m_grid->idx(x, 0)] = (*field)[m_grid->idx(x, m_height - 2)];
            (*field)[m_grid->idx(x, m_height - 1)] = (*field)[m_grid->idx(x, 1)];
        }
        for (std::size_t y = 0; y < m_height; ++y) {
            (*field)[m_grid->idx(0, y)] = (*field)[m_grid->idx(m_width - 2, y)];
            (*field)[m_grid->idx(m_width - 1, y)] = (*field)[m_grid->idx(1, y)];
        }
    } else if (m_bc == BoundaryCondition::OPEN) {
        for (std::size_t x = 0; x < m_width; ++x) {
            (*field)[m_grid->idx(x, 0)] = (*field)[m_grid->idx(x, 1)];
            (*field)[m_grid->idx(x, m_height - 1)] = (*field)[m_grid->idx(x, m_height - 2)];
        }
        for (std::size_t y = 0; y < m_height; ++y) {
            (*field)[m_grid->idx(0, y)] = (*field)[m_grid->idx(1, y)];
            (*field)[m_grid->idx(m_width - 1, y)] = (*field)[m_grid->idx(m_width - 2, y)];
        }
    }
}

void Simulator::project() {
    PROFILE_SCOPE("Simulator::project");
    compute_divergence();
    solve_pressure();
    auto& u = m_grid->u_new(); auto& v = m_grid->v_new(); auto& p = m_grid->p();
    auto& u0 = m_grid->u(); auto& v0 = m_grid->v();

    #pragma omp parallel for collapse(2) schedule(static)
    for (std::size_t y = 1; y < m_height - 1; ++y) {
        for (std::size_t x = 1; x < m_width - 1; ++x) {
            std::size_t index = m_grid->idx(x, y);
            if (m_grid->obstacle()[index] == 0) {    
                const float b = beta(x, y);
                u[index] = u0[index] - b * (p[m_grid->idx(x + 1, y)] - p[m_grid->idx(x - 1, y)]) * 0.5f;
                v[index] = v0[index] - b * (p[m_grid->idx(x, y + 1)] - p[m_grid->idx(x, y - 1)]) * 0.5f;
            } else {
                u[index] = 0.0f; // obstacle cells have zero velocity
                v[index] = 0.0f; // obstacle cells have zero velocity
            }
        }
    }
    set_bounds(&u, 1);
    set_bounds(&v, 2);
    m_grid->swap_velocities(); // update the main velocity fields with the projected values
}
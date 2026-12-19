#pragma once
#include <grid-fluid/grid.hpp>
#include <string>

namespace scenarios {
    Grid dye_block(std::size_t width, std::size_t height);
    Grid dye_circle(std::size_t width, std::size_t height);
    Grid smoke_plume(std::size_t width, std::size_t height);
    Grid smoke_plume_with_obstacle(std::size_t width, std::size_t height);
    Grid horizontal_jet(std::size_t width, std::size_t height);
    Grid horizontal_stream(std::size_t width, std::size_t height);
    Grid liquid_block(std::size_t width, std::size_t height);
    Grid buoyant_dye_circle(std::size_t width, std::size_t height);
    Grid dense_horizontal_stream(std::size_t width, std::size_t height);
    Grid create(const std::string& name, std::size_t width, std::size_t height);
}
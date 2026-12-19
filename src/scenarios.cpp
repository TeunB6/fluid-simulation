#include <grid-fluid/scenarios.hpp>

Grid scenarios::dye_block(std::size_t width, std::size_t height) {
    Grid grid(width, height, 0.0f, 0.0001f, 0.0001f);
    for (std::size_t y = height * 2 / 3; y < height * 5 / 6; ++y)
        for (std::size_t x = width * 2 / 5; x < width * 3 / 5; ++x)
            grid.add_density(x, y, 1.0f);
    return grid;
}

Grid scenarios::dye_circle(std::size_t width, std::size_t height) {
    Grid grid(width, height, 0.0f, 0.0001f, 0.0001f);
    const float cx = width / 2.0f;
    const float cy = height / 2.0f;
    const float r = std::min(width, height) / 6.0f;
    for (std::size_t y = 0; y < height; ++y)
        for (std::size_t x = 0; x < width; ++x) {
            const float dx = x - cx;
            const float dy = y - cy;
            if (dx * dx + dy * dy < r * r)
                grid.add_density(x, y, 1.0f);
        }
    return grid;
}

Grid scenarios::buoyant_dye_circle(std::size_t width, std::size_t height) {
    Grid grid(width, height, 0.0f, 0.0001f, 0.0001f, -10.0f); 
    const float cx = width / 2.0f;
    const float cy = height / 2.0f;
    const float r = std::min(width, height) / 6.0f;
    for (std::size_t y = 0; y < height; ++y)
        for (std::size_t x = 0; x < width; ++x) {
            const float dx = x - cx;
            const float dy = y - cy;
            if (dx * dx + dy * dy < r * r)
                grid.add_density(x, y, 1.0f);
        }
    return grid;
}

Grid scenarios::smoke_plume(std::size_t width, std::size_t height) {
    Grid grid(width, height, 0.0f, 0.0001f, 0.0001f);
    // add source of density at the bottom center
    for (std::size_t y = 0; y < height / 6; ++y)
        for (std::size_t x = width * 2 /5; x < width * 3 / 5; ++x) {
            grid.add_source(x, y, 1.0f);
            grid.add_force(x, y, 0.0f, 100.0f); // upward force
        }
    return grid;
}

Grid scenarios::smoke_plume_with_obstacle(std::size_t width, std::size_t height) {
    Grid grid(width, height, 0.0f, 0.0001f, 0.0001f);
    // add source of density at the bottom center
    for (std::size_t y = 0; y < height / 6; ++y)
        for (std::size_t x = width * 2 /5; x < width * 3 / 5; ++x) {
            grid.add_source(x, y, 1.0f);
            grid.add_force(x, y, 0.0f, 100.0f); // upward force
        }
    // add a horizontal obstacle in the middle
    for (std::size_t x = width / 4; x < width * 3 / 4; ++x)
        grid.add_obstacle(x, height / 2);
    return grid;
}

Grid scenarios::horizontal_jet(std::size_t width, std::size_t height) {
    Grid grid(width, height, 0.0f, 0.0001f, 0.0001f);
    // add a horizontal jet of density in the middle
    for (std::size_t y = height / 3; y < height * 2 / 3; ++y)
    for (std::size_t x = width / 6; x < width * 5 / 6; ++x) {
            grid.add_density(x, y, 1.0f);
            grid.add_force(x, y, 100.0f, 0.0f); // rightward force
        }
        return grid;
    }
    
Grid scenarios::horizontal_stream(std::size_t width, std::size_t height) {
    Grid grid(width, height, 0.0f, 0.0001f, 0.0001f);
    // add a horizontal stream of density in the middle
    for (std::size_t y = height / 3; y < height * 2 / 3; ++y)
        for (std::size_t x = 0; x < width / 50; ++x) {
            grid.add_source(x, y, 0.2f);
        }

    for (std::size_t y = height / 3; y < height * 2 / 3; ++y)
        for (std::size_t x = 0; x < width / 2; ++x) {
            grid.add_force(x, y, 100.0f, 0.0f); // rightward force
        }
    return grid;
}

Grid scenarios::dense_horizontal_stream(std::size_t width, std::size_t height) {
    Grid grid(width, height, 0.0f, 0.0001f, 0.0001f, 10.0f); // negative density contrast for buoyancy
    // add a horizontal stream of density in the middle
    for (std::size_t y = height / 3; y < height * 2 / 3; ++y)
        for (std::size_t x = 0; x < width / 50; ++x) {
            grid.add_source(x, y, 0.5f);
        }

    for (std::size_t y = height / 3; y < height * 2 / 3; ++y)
        for (std::size_t x = 0; x < width / 2; ++x) {
            grid.add_force(x, y, 100.0f, 0.0f); // rightward force
        }
    return grid;
}

Grid scenarios::liquid_block(std::size_t width, std::size_t height) {
    Grid grid(width, height, 0.0f, 0.001f, 0.f, 10.0f); // liquid is 11x heavier than air
    for (std::size_t y = height / 3; y < height * 2/3; ++y)
        for (std::size_t x = width / 5; x < width * 4 / 5; ++x)
            grid.add_density(x, y, 1.0f);
    return grid;
}
    
Grid scenarios::create(const std::string& name, std::size_t width, std::size_t height) {
    if (name == "dye_block") return dye_block(width, height);
    if (name == "dye_circle") return dye_circle(width, height);
    if (name == "smoke_plume") return smoke_plume(width, height);
    if (name == "smoke_plume_with_obstacle") return smoke_plume_with_obstacle(width, height);
    if (name == "horizontal_jet") return horizontal_jet(width, height);
    if (name == "horizontal_stream") return horizontal_stream(width, height);
    if (name == "liquid_block") return liquid_block(width, height);
    if (name == "buoyant_dye_circle") return buoyant_dye_circle(width, height);
    if (name == "dense_horizontal_stream") return dense_horizontal_stream(width, height);
    // default scenario
    return dye_block(width, height);
}
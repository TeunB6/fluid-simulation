#include <grid-fluid/grid.hpp>
#include <grid-fluid/simulator.hpp>
#include <grid-fluid/renderer.hpp>
#include <grid-fluid/scenarios.hpp>
#include <grid-fluid/profiler.hpp>
#include <omp.h>
#include <cstdio>
#include <memory>
#include <string>

int main(int argc, char** argv) {
    profiler::reset(); // wall-clock for the report starts here
    const std::size_t N = 128;

    omp_set_num_threads(omp_get_max_threads() / 2); // use all available threads for OpenMP parallelization

    std::string scene = "default";
    constexpr char scenePrefix[] = "-scene:";
    BoundaryCondition boundaryCondition = BoundaryCondition::REFLECTIVE;
    constexpr char boundaryPrefix[] = "-bc:";
    for (int i = 1; i < argc; ++i) {
        const std::string argument(argv[i]);
        if (argument.rfind(scenePrefix, 0) == 0) {
            scene = argument.substr(sizeof(scenePrefix) - 1);
        } else if (argument.rfind(boundaryPrefix, 0) == 0) {
            const std::string flag = argument.substr(sizeof(boundaryPrefix) - 1);
            if (flag == "cyclic") {
                boundaryCondition = BoundaryCondition::CYCLIC;
            } else if (flag == "open") {
                boundaryCondition = BoundaryCondition::OPEN;
            } else {
                boundaryCondition = BoundaryCondition::REFLECTIVE;
            }
        }
    }

    Grid grid = [&] {
        PROFILE_SCOPE("setup: scenario");
        return scenarios::create(scene, 2*N, N);
    }();

    Simulator sim(grid, boundaryCondition);
    // (Renderer must outlive the loop; timed through a scope that ends right after construction)
    std::unique_ptr<Renderer> rendererPtr;
    {
        PROFILE_SCOPE("setup: renderer (window + GL)");
        rendererPtr = std::make_unique<Renderer>(2*800, 800, "Fluid Simulation");
    }
    Renderer& renderer = *rendererPtr;

    std::size_t frames = 0;
    while (!renderer.shouldClose()) {
        PROFILE_SCOPE("frame");
        sim.step();
        renderer.beginFrame();
        renderer.draw(sim.data());
        renderer.endFrame();
        ++frames;
    }

    rendererPtr.reset(); // destroy the window before printing
    std::printf("Frames: %zu\n", frames);
    profiler::report();
    return 0;
}

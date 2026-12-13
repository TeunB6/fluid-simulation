#include <grid-fluid/grid.hpp>
#include <grid-fluid/simulator.hpp>
#include <grid-fluid/renderer.hpp>
#include <grid-fluid/scenarios.hpp>

#include <string>

int main(int argc, char** argv) {
    const std::size_t N = 128;

    std::string scene = "default";
    constexpr char scenePrefix[] = "-scene:";
    for (int i = 1; i < argc; ++i) {
        const std::string argument(argv[i]);
        if (argument.rfind(scenePrefix, 0) == 0) {
            scene = argument.substr(sizeof(scenePrefix) - 1);
        }
    }

    Grid grid = scenarios::create(scene, 2*N, N);


    Simulator sim(grid);
    Renderer renderer(2*800, 800, "Fluid Simulation");

    while (!renderer.shouldClose()) {
        sim.step();
        renderer.beginFrame();
        renderer.draw(sim.data());
        renderer.endFrame();
    }
    return 0;
}

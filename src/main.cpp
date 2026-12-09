#include "polyscope/polyscope.h"
#include "polyscope/surface_mesh.h"
#include "obj_reader.h"


void callback() {

    ImGui::PushItemWidth(100);
    ImGuiIO &io = ImGui::GetIO();
    if (ImGui::Button("cool geometry process"))
    {


    }

}
int main(int argc, char **argv) {

    // Options
    polyscope::options::autocenterStructures = true;
    polyscope::view::windowWidth = 1024;
    polyscope::view::windowHeight = 1024;

    // Initialize polyscope
    polyscope::init();


    std::vector<glm::vec3> vertices;
    std::vector<std::vector<int>> faces;

    readOBJ("../data/mesh/bunny.obj", vertices, faces);
    auto mesh = polyscope::registerSurfaceMesh("input mesh", vertices, faces);
    mesh->resetTransform();

    // Add the callback
    polyscope::state::userCallback = callback;

    // Show the gui
    polyscope::show();

    return 0;
}

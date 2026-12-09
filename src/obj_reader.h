#include <fstream>
#include <sstream>
#include <string>
#include <vector>
// to include Eigen
#include <igl/readOBJ.h>

void readOBJ(
        const std::string& path,
        std::vector<glm::vec3>& points,
        std::vector<std::vector<int>>& faces)
{
    std::ifstream file(path);

    if (!file.is_open())
    {
        throw std::runtime_error("Cannot open OBJ file: " + path);
    }

    points.clear();
    faces.clear();

    std::string line;

    while (std::getline(file, line))
    {
        std::istringstream iss(line);
        std::string prefix;

        iss >> prefix;

        // Vertex position
        if (prefix == "v")
        {
            float x, y, z;
            if (iss >> x >> y >> z)
                points.emplace_back(x, y, z);
        }
            // Face
        else if (prefix == "f")
        {
            std::vector<int> face;
            std::string vertex;

            while (iss >> vertex)
            {
                // Handle v, v/vt, v//vn, v/vt/vn
                size_t slash = vertex.find('/');

                std::string indexStr = vertex.substr(0, slash);

                int index = std::stoi(indexStr);

                // OBJ uses 1-based indices
                if (index > 0)
                    face.push_back(index - 1);
                else
                    face.push_back(static_cast<int>(points.size()) + index);
            }

            if (!face.empty())
                faces.push_back(std::move(face));
        }
    }
}
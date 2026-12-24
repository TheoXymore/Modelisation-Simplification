
#include <glm/glm.hpp>
#include <glm/gtx/hash.hpp>

#include "glm/ext/vector_float3.hpp"
#include "glm/ext/vector_int3.hpp"
#include "polyscope/point_cloud.h"
#include "polyscope/polyscope.h"
#include "polyscope/surface_mesh.h"
#include "obj_reader.h"
#include <iostream>
#include <unordered_map>
#include <vector>
#include <fstream>

const int R = 8;

void callback() {

    ImGui::PushItemWidth(100);
    ImGuiIO &io = ImGui::GetIO();
    if (ImGui::Button("cool geometry process"))
    {


    }

}

void computeBoundingBox(const std::vector<glm::vec3> &vertices, glm::vec3 &Bmin, glm::vec3 &Bmax){
    float minX = vertices[0].x,minY = vertices[0].y,minZ = vertices[0].z;
    float maxX = vertices[0].x,maxY = vertices[0].y,maxZ = vertices[0].z;

    for (const glm::vec3 vertex : vertices){
        if (vertex.x < minX) minX = vertex.x;
        if (vertex.y < minY) minY = vertex.y;
        if (vertex.z < minZ) minZ = vertex.z;
        if (vertex.x > maxX) maxX = vertex.x;
        if (vertex.y > maxY) maxY = vertex.y;
        if (vertex.z > maxZ) maxZ = vertex.z;
    }

    Bmin = glm::vec3(minX,minY,minZ);
    Bmax = glm::vec3(maxX,maxY,maxZ);
}

float cellSize(const glm::vec3 &bmin, const glm::vec3 &bmax, int R){
    glm::vec3 dimensions = bmax - bmin;
    return std::max({dimensions.x,dimensions.y,dimensions.z})/float(R);
}

glm::ivec3 getGridCoordinates(const glm::vec3& p, const glm::vec3& bmin, float cellSize){
    return (p-bmin) / cellSize;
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
    
    std::vector<int> vertexCluster;
    std::unordered_map<glm::ivec3, int> vertexMap;

    readOBJ("../data/mesh/horse.obj", vertices, faces);
    auto mesh = polyscope::registerSurfaceMesh("input mesh", vertices, faces);
    mesh->resetTransform();
    printf("Nombre de sommets du maillage chargé : %zu\n",vertices.size());
    printf("Nombre de faces du maillage chargé : %zu\n",faces.size());
    glm::vec3 Bmin;
    glm::vec3 Bmax;
    computeBoundingBox(vertices, Bmin, Bmax);
    glm::vec3 dimensions = Bmax - Bmin;
    printf("Dimensions du maillage : %f, %f, %f\n",dimensions.x,dimensions.y,dimensions.z);
    printf("Point min : %f, %f, %f\n",Bmin.x,Bmin.y,Bmin.z);
    printf("Point max : %f, %f, %f\n",Bmax.x,Bmax.y,Bmax.z);
    glm::ivec3 g = getGridCoordinates(vertices[100], Bmin, cellSize(Bmin, Bmax, R));
    printf("Coordonnées dans la grille du point n°100 : %d, %d, %d\n",g.x,g.y,g.z);

    std::vector<glm::vec3> min = { Bmin };
    polyscope::PointCloud* pcmin = polyscope::registerPointCloud("Point minimum de la bounding box", min);
    pcmin->setPointRadius(0.02);
    pcmin->setPointColor({0.f, 0.f, 1.f});

    std::vector<glm::vec3> max = { Bmax };
    polyscope::PointCloud* pcmax = polyscope::registerPointCloud("point maximum de la bounding box", max);
    pcmax->setPointRadius(0.02);
    pcmax->setPointColor({1.f, 0.f, 0.f});

    std::vector<glm::vec3> corners;
    for (int i = 0; i < 8; i++) {
        corners.push_back(glm::vec3(
            (i & 1) ? Bmax.x : Bmin.x,
            (i & 2) ? Bmax.y : Bmin.y,
            (i & 4) ? Bmax.z : Bmin.z));
    }
    auto* pc = polyscope::registerPointCloud("Bounding box", corners);
    pc->setPointRadius(0.015);


    pcmin->resetTransform();
    pcmax->resetTransform();
    pc->resetTransform();

    // Add the callback
    polyscope::state::userCallback = callback;

    //Exercice 3
    int size = vertices.size();
    vertexCluster.resize(size);
    const float CELLSIZE = cellSize(Bmin, Bmax,R);

    for (int i=0;i<size;i++){
        glm::ivec3 gridCoord = getGridCoordinates(vertices[i], Bmin, CELLSIZE);
        
        if (vertexMap.count(gridCoord) == 0){
            int id = vertexMap.size();
            vertexMap[gridCoord] = id;
        }
        vertexCluster[i] = vertexMap[gridCoord];
    }

    mesh->addVertexScalarQuantity("Identifiant de cellule", vertexCluster);

    //Exercice 4
    std::vector<glm::vec3> simplifiedPoints;  //vecteur contenant les sommes des positions des points au sein d'une cellule
    std::vector<int> cellPointsNb;          //vecteur contenant le nombre de points dans une cellule
    simplifiedPoints.resize(vertexMap.size());
    cellPointsNb.resize(vertexMap.size());

    for(int i=0;i<size;i++){
        const glm::vec3 position = vertices[i];
        const glm::ivec3 gridCoord = getGridCoordinates(position, Bmin, CELLSIZE);

        int id = vertexMap[gridCoord];
        simplifiedPoints[id]+=position;
        cellPointsNb[id]++;
    }

    size = simplifiedPoints.size();
    for (int i=0;i<size;i++){
        simplifiedPoints[i]/=cellPointsNb[i];
    }

    //Exercice 5
    std::vector<std::vector<int>> simplifiedFaces;
    std::set<std::vector<int>> facesVues;

    for (std::vector<int> face :faces){
        int a = vertexCluster[face[0]];
        int b = vertexCluster[face[1]];
        int c = vertexCluster[face[2]];

        if (a == b || a == c || b == c) continue; //suppression des triangles dégénérés

        std::vector<int> triangle = {a,b,c};
        std::sort(triangle.begin(),triangle.end());
        if (!facesVues.insert(triangle).second) continue; //face déjà existante

        simplifiedFaces.push_back({a,b,c});
    }

    //Exercice 6

    auto mesh2 = polyscope::registerSurfaceMesh("mesh simplifié", simplifiedPoints, simplifiedFaces);
    mesh2->resetTransform();

    int sommetInit = mesh->nVertices();
    int sommetFin = mesh2->nVertices();
    int facesInit = mesh->nFaces();
    int facesFin = mesh2->nFaces();

    std::cout<<"Résolution : " << R << std::endl;
    std::cout<<"Sommets Initiaux : "<< sommetInit<< " ; Sommets finaux : " << sommetFin << std::endl;
    std::cout<<"Faces Initiales : "<< facesInit<< " ; Faces finales : " << facesFin << std::endl;
    std::cout<<"Taux de réduction sommets: "<< 1-(float(sommetFin)/sommetInit)<<std::endl;
    std::cout<<"Taux de réduction faces "<< 1-(float(facesFin)/facesInit)<<std::endl;

    std::ofstream out("simplifie_R" + std::to_string(R) + ".obj");
    for (const auto &p : simplifiedPoints) out << "v " << p.x << ' ' << p.y << ' ' << p.z << '\n';
    for (const auto &f : simplifiedFaces) out << "f " << f[0]+1 << ' ' << f[1]+1 << ' ' << f[2]+1 << '\n';

    // Show the gui
    polyscope::show();

    return 0;
}

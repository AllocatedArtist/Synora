#pragma once

#include <SynoraEngine/project/assets/ModelData.h>

#include <glm/vec3.hpp>

namespace SYN {
class Geometry {
  public:
    static ModelData createPlane(uint32_t resolution = 16);

    static ModelData createCube();

    static ModelData createSphere(uint32_t slices = 16, uint32_t stacks = 16);

    static ModelData createCylinder(float radius, float height,
                                    uint32_t resolution = 16);

    static ModelData createCone(float radius, float height,
                                uint32_t resolution = 16);

    static ModelData createCapsule(float radius, float height,
                                   uint32_t capSegments = 4,
                                   uint32_t radialSegments = 8);

  public:
    static void addVertex(MeshData &mesh, glm::vec3 position,
                          glm::vec3 normal = glm::vec3(0.0f),
                          glm::vec2 uv = glm::vec2(0.0f));

    static void addTriangle(MeshData &mesh, glm::vec3 a, glm::vec3 b,
                            glm::vec3 c);

    static void addQuad(MeshData &mesh, glm::vec3 a, glm::vec3 b, glm::vec3 c,
                        glm::vec3 d);

    // Only triangle fan triangulation
    // TODO: Use ear-clipping instead?
    static void addFace(MeshData &mesh, std::vector<glm::vec3> vertices);

  private:
    Geometry() = default;
};
} // namespace SYN

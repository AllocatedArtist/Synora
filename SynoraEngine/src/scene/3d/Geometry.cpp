#include <SynoraEngine/scene/3d/Geometry.h>

namespace SYN {

void Geometry::addVertex(MeshData &mesh, glm::vec3 position, glm::vec3 normal,
                         glm::vec2 uv) {
    mesh.vertices.emplace_back(Vertex{position, normal, uv});
}

void Geometry::addTriangle(MeshData &mesh, glm::vec3 a, glm::vec3 b,
                           glm::vec3 c) {
    glm::vec3 ab = b - a;
    glm::vec3 ac = c - a;

    glm::vec3 normal = glm::normalize(glm::cross(ab, ac));

    addVertex(mesh, a, normal);
    addVertex(mesh, b, normal);
    addVertex(mesh, c, normal);
}

void Geometry::addQuad(MeshData &mesh, glm::vec3 a, glm::vec3 b, glm::vec3 c,
                       glm::vec3 d) {
    addTriangle(mesh, a, b, c);
    addTriangle(mesh, c, d, a);
}

void Geometry::addFace(MeshData &mesh, std::vector<glm::vec3> vertices) {
    if (vertices.size() < 3)
        return;

    for (uint32_t i = 1; i < vertices.size() - 1; ++i) {
        addTriangle(mesh, vertices.at(0), vertices.at(i), vertices.at(i + 1));
    }
}

ModelData Geometry::createPlane(uint32_t resolution) {
    MeshData mesh;
    glm::vec3 position = glm::vec3(-0.5f, 0.0f, -0.5f);
    glm::vec3 normal = glm::vec3(0.0f, 1.0f, 0.0f);
    float offset = 1.0f / resolution;

    std::vector<glm::vec3> vertices;

    for (uint32_t i = 0; i <= resolution; ++i) {
        for (uint32_t j = 0; j <= resolution; ++j) {
            vertices.push_back(position);
            position.z += offset;
        }
        position.z = -0.5f;
        position.x += offset;
    }

    uint32_t height = resolution + 1;
    for (uint32_t x = 0; x < resolution; ++x) {
        for (uint32_t y = 0; y < resolution; ++y) {
            uint32_t v0 = y + x * height;
            uint32_t v1 = v0 + 1;
            uint32_t v2 = v1 + height;
            uint32_t v3 = v0 + height;

            addQuad(mesh, vertices.at(v0), vertices.at(v1), vertices.at(v2),
                    vertices.at(v3));
        }
    }

    return ModelData{{mesh}};
}

ModelData Geometry::createCube() {
    MeshData mesh;

    // https://danielsieger.com/blog/2021/01/03/generating-platonic-solids.html

    float a = 1.0f;

    // add the 8 vertices
    auto v0 = glm::vec3(-a, -a, -a);
    auto v1 = glm::vec3(a, -a, -a);
    auto v2 = glm::vec3(a, a, -a);
    auto v3 = glm::vec3(-a, a, -a);
    auto v4 = glm::vec3(-a, -a, a);
    auto v5 = glm::vec3(a, -a, a);
    auto v6 = glm::vec3(a, a, a);
    auto v7 = glm::vec3(-a, a, a);

    // add the 6 faces
    addQuad(mesh, v3, v2, v1, v0);
    addQuad(mesh, v2, v6, v5, v1);
    addQuad(mesh, v5, v6, v7, v4);
    addQuad(mesh, v0, v4, v7, v3);
    addQuad(mesh, v3, v7, v6, v2);
    addQuad(mesh, v1, v5, v4, v0);

    return ModelData{{mesh}};
}

ModelData Geometry::createSphere(uint32_t slices, uint32_t stacks) {
    MeshData mesh;

    // https://danielsieger.com/blog/2021/03/27/generating-spheres.html

    std::vector<glm::vec3> vertices;

    // add top vertex
    vertices.emplace_back(0, 1.0f, 0);

    // generate vertices per stack / slice
    for (int i = 0; i < stacks - 1; i++) {
        auto phi = M_PI * double(i + 1) / double(stacks);
        for (int j = 0; j < slices; j++) {
            auto theta = 2.0 * M_PI * double(j) / double(slices);
            auto x = std::sin(phi) * std::cos(theta);
            auto y = std::cos(phi);
            auto z = std::sin(phi) * std::sin(theta);
            vertices.emplace_back(x, y, z);
        }
    }

    // add bottom vertex
    vertices.emplace_back(0, -1.0f, 0);

    auto v0 = vertices.front();
    auto v1 = vertices.back();

    // add top / bottom triangles
    for (int i = 0; i < slices; ++i) {
        auto i0 = i + 1;
        auto i1 = (i + 1) % slices + 1;
        addTriangle(mesh, v0, vertices.at(i1), vertices.at(i0));
        i0 = i + slices * (stacks - 2) + 1;
        i1 = (i + 1) % slices + slices * (stacks - 2) + 1;
        addTriangle(mesh, v1, vertices.at(i0), vertices.at(i1));
    }

    // add quads per stack / slice
    for (int j = 0; j < stacks - 2; j++) {
        auto j0 = j * slices + 1;
        auto j1 = (j + 1) * slices + 1;
        for (int i = 0; i < slices; i++) {
            auto i0 = j0 + i;
            auto i1 = j0 + (i + 1) % slices;
            auto i2 = j1 + (i + 1) % slices;
            auto i3 = j1 + i;
            addQuad(mesh, vertices.at(i0), vertices.at(i1), vertices.at(i2),
                    vertices.at(i3));
        }
    }

    return ModelData{{mesh}};
}

ModelData Geometry::createCylinder(float radius, float height,
                                   uint32_t resolution) {
    MeshData mesh;
    // https://danielsieger.com/blog/2021/05/03/generating-primitive-shapes.html

    std::vector<glm::vec3> vertices;
    std::vector<glm::vec3> bottomVertices;
    std::vector<glm::vec3> topVertices;

    float halfHeight = height * 0.5f;

    for (size_t i = 0; i < resolution; i++) {
        float ratio = i / (float)(resolution);

        float r = ratio * (M_PI * 2.0);
        float x = std::cos(r) * radius;
        float z = -std::sin(r) * radius;

        glm::vec3 v(x, -halfHeight, z);
        bottomVertices.push_back(v);
        v = glm::vec3(x, halfHeight, z);
        topVertices.push_back(v);

        vertices.push_back(bottomVertices.back());
        vertices.push_back(topVertices.back());
    }

    // add faces around the cylinder
    for (size_t i = 0; i < resolution; i++) {
        auto ii = i * 2;
        auto jj = (ii + 2) % (resolution * 2);
        auto kk = (ii + 3) % (resolution * 2);
        auto ll = ii + 1;
        addQuad(mesh, vertices.at(ii), vertices.at(jj), vertices.at(kk),
                vertices.at(ll));
    }

    // add top polygon
    addFace(mesh, topVertices);

    // reverse order for consistent face orientation
    std::reverse(bottomVertices.begin(), bottomVertices.end());

    // add bottom polygon
    addFace(mesh, bottomVertices);

    return ModelData{{mesh}};
}

ModelData Geometry::createCone(float radius, float height,
                               uint32_t resolution) {
    // https://danielsieger.com/blog/2021/05/03/generating-primitive-shapes.html

    MeshData mesh;

    float halfHeight = height * 0.5f;

    // add vertices subdividing a circle
    std::vector<glm::vec3> baseVertices;
    for (size_t i = 0; i < resolution; i++) {
        float ratio = static_cast<float>(i) / (resolution);
        float r = ratio * (M_PI * 2.0);

        float x = std::cos(r) * radius;
        float z = -std::sin(r) * radius;

        auto v = glm::vec3(x, -halfHeight, z);
        baseVertices.push_back(v);
    }

    // add the tip of the cone
    glm::vec3 v0(0.0, halfHeight, 0.0f);

    // generate triangular faces
    for (size_t i = 0; i < resolution; i++) {
        auto ii = (i + 1) % resolution;
        addTriangle(mesh, v0, baseVertices.at(i), baseVertices.at(ii));
    }

    // reverse order for consistent face orientation
    std::reverse(baseVertices.begin(), baseVertices.end());

    // add polygonal base face
    addFace(mesh, baseVertices);

    return {{mesh}};
}

ModelData Geometry::createCapsule(float radius, float height,
                                  uint32_t capSegments,
                                  uint32_t radialSegments) {
    MeshData mesh;

    std::vector<glm::vec3> topVertices;
    std::vector<glm::vec3> bottomVertices;
    std::vector<glm::vec3> vertices;

    float halfHeight = height * 0.5f;
    float radialRatio = 1.0f / radialSegments;

    for (uint32_t i = 0; i < radialSegments; ++i) {
        float r = i * radialRatio * 2.0f * M_PI;
        float x = std::cosf(r) * radius;
        float z = -std::sinf(r) * radius;

        glm::vec3 v(x, -halfHeight, z);
        bottomVertices.push_back(v);
        v.y = halfHeight;
        topVertices.push_back(v);
        vertices.push_back(bottomVertices.back());
        vertices.push_back(topVertices.back());
    }

    for (uint32_t i = 0; i < radialSegments; ++i) {
        uint32_t v0 = i * 2;
        uint32_t v1 = (v0 + 2) % (radialSegments * 2);
        uint32_t v2 = (v0 + 3) % (radialSegments * 2);
        uint32_t v3 = v0 + 1;

        addQuad(mesh, vertices.at(v0), vertices.at(v1), vertices.at(v2),
                vertices.at(v3));
    }

    std::vector<glm::vec3> topHemisphere;
    std::vector<glm::vec3> bottomHemisphere;

    float capRatio = 1.0f / capSegments;
    for (uint32_t i = 1; i < capSegments; ++i) {
        float phi = i * capRatio * M_PI * 0.5f;
        float ringRadius = radius * std::cosf(phi);

        float y = std::sinf(phi) * radius;

        for (uint32_t j = 0; j < radialSegments; ++j) {
            float r = j * radialRatio * 2.0f * M_PI;
            float x = std::cosf(r) * ringRadius;
            float z = -std::sinf(r) * ringRadius;

            topHemisphere.emplace_back(x, halfHeight + y, z);
        }
    }

    for (uint32_t i = capSegments - 1; i >= 1; --i) {
        float phi = i * capRatio * M_PI * 0.5f;
        float ringRadius = radius * std::cosf(phi);

        float y = std::sinf(phi) * radius;

        for (uint32_t j = 0; j < radialSegments; ++j) {
            float r = j * radialRatio * 2.0f * M_PI;
            float x = std::cosf(r) * ringRadius;
            float z = -std::sinf(r) * ringRadius;

            bottomHemisphere.emplace_back(x, -halfHeight - y, z);
        }
    }

    std::reverse(bottomHemisphere.begin(), bottomHemisphere.end());
    std::reverse(bottomVertices.begin(), bottomVertices.end());

    bottomHemisphere.emplace_back(0.0f, -halfHeight - radius, 0.0f);
    topHemisphere.emplace_back(0.0f, halfHeight + radius, 0.0f);

    glm::vec3 topPoint = topHemisphere.back();
    glm::vec3 bottomPoint = bottomHemisphere.back();

    auto generateCap = [&radialSegments, &mesh,
                        &capSegments](const std::vector<glm::vec3> &hemisphere,
                                      const std::vector<glm::vec3> &base) {
        glm::vec3 maxPoint = hemisphere.back();
        for (uint32_t i = 0; i < radialSegments; ++i) {
            uint32_t v0 = i;
            uint32_t v1 = (i + 1) % radialSegments;

            addQuad(mesh, base.at(v0), base.at(v1), hemisphere.at(v1),
                    hemisphere.at(v0));
        }

        for (uint32_t i = 0; i < capSegments - 2; ++i) {
            uint32_t currentRing = i * radialSegments;
            uint32_t nextRing = (i + 1) * radialSegments;
            for (uint32_t j = 0; j < radialSegments; ++j) {
                uint32_t v0 = currentRing + j;
                uint32_t v1 = v0 + 1;
                uint32_t v2 = nextRing + j + 1;
                uint32_t v3 = nextRing + j;

                if (v1 >= currentRing + radialSegments)
                    v1 = currentRing;
                if (v2 >= nextRing + radialSegments)
                    v2 = nextRing;

                addQuad(mesh, hemisphere.at(v0), hemisphere.at(v1),
                        hemisphere.at(v2), hemisphere.at(v3));
            }
        }

        uint32_t baseOffset = hemisphere.size() - 1 - radialSegments;

        for (uint32_t j = baseOffset; j < baseOffset + radialSegments; ++j) {
            uint32_t v1 = j;
            uint32_t v2 = j + 1;
            if (v2 >= baseOffset + radialSegments)
                v2 = baseOffset;

            addTriangle(mesh, maxPoint, hemisphere.at(v1), hemisphere.at(v2));
        }
    };

    // Top hemisphere

    generateCap(topHemisphere, topVertices);

    // Bottom hemisphere

    generateCap(bottomHemisphere, bottomVertices);

    return {{mesh}};
}

} // namespace SYN

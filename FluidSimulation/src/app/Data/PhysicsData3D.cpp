#include "PhysicsData3D.h"
#include <random>
#include <cmath>
#include <algorithm>

void PhysicsData3D::OrganiseFluidParticles(int count, float spacing)
{
    FluidData3D fluidData;
    fluidData.resize(count);

    int sideLength = (int)std::ceil(std::cbrt((float)count));

    glm::vec3 centre = BoundaryParameters.ParticleDomain.centre();
    float gridWidth = (sideLength - 1) * spacing;
    glm::vec3 origin = centre - glm::vec3(gridWidth / 2.0f);

    std::mt19937 rng(12345);
    std::uniform_real_distribution<float> jitterDistribution(-1.0f, 1.0f);
    float jitterScale = 0.02f * spacing;

    for (int i = 0; i < count; i++) {
        int col = i % sideLength;
        int row = (i / sideLength) % sideLength;
        int layer = i / (sideLength * sideLength);

        glm::vec3 position{ origin.x + col * spacing, origin.y + row * spacing, origin.z + layer * spacing };
        glm::vec3 jitter{ jitterDistribution(rng), jitterDistribution(rng), jitterDistribution(rng) };

        fluidData.Positions[i] = glm::vec4(position + jitterScale * jitter, 0.0f);
    }

    FluidData = std::move(fluidData);

    ReinitGPUBuffers = true;
}

void PhysicsData3D::OrganiseBoundaryParticles()
{
    float d = FluidParameters.ParticleSpacing;
    float offset = d / 2;

    BoundingBox3D domain = BoundaryParameters.ParticleDomain;

    BoundingBox3D surfaceToSample = BoundingBox3D(domain.min() - glm::vec3(offset), domain.max() + glm::vec3(offset));

    BoundaryData.clear();

    int nx = std::max(1, (int)std::round(surfaceToSample.width() / d));
    int ny = std::max(1, (int)std::round(surfaceToSample.height() / d));
    int nz = std::max(1, (int)std::round(surfaceToSample.depth() / d));

    float dx = surfaceToSample.width() / nx;
    float dy = surfaceToSample.height() / ny;
    float dz = surfaceToSample.depth() / nz;

    // all grid points minus the interior ones
    size_t total = (size_t)(nx + 1) * (ny + 1) * (nz + 1);
    size_t interior = (size_t)std::max(0, nx - 1) * std::max(0, ny - 1) * std::max(0, nz - 1);
    BoundaryData.reserve(total - interior);

    for (int i = 0; i <= nx; i++) {
        for (int j = 0; j <= ny; j++) {
            for (int k = 0; k <= nz; k++) {

                bool onSurface = i == 0 || i == nx || j == 0 || j == ny || k == 0 || k == nz;
                if (!onSurface) continue;

                glm::vec3 position{
                    surfaceToSample.xmin() + i * dx,
                    surfaceToSample.ymin() + j * dy,
                    surfaceToSample.zmin() + k * dz
                };

                BoundaryData.Positions.push_back(glm::vec4(position, 0.0f));
            }
        }
    }

    BoundaryParameters.Stale = true;
}
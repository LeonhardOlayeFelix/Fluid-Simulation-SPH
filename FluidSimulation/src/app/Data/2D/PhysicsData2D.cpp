#include "PhysicsData2D.h"
#include <random>

void PhysicsData2D::OrganiseFluidParticles(int count, float spacing)
{
    FluidData2D fluidData;
    fluidData.resize(count);

    int sideLength = (int)std::ceil(std::sqrt((float)count));

    glm::vec2 centre = BoundaryParameters.ParticleDomain.centre();
    float gridWidth = (sideLength - 1) * spacing;
    glm::vec2 origin = centre - glm::vec2(gridWidth / 2.0f);

    std::mt19937 rng(12345);
    std::uniform_real_distribution<float> jitterDistribution(-1.0f, 1.0f);
    float jitterScale = 0.02f * spacing;

    for (int i = 0; i < count; i++) {
        int row = i / sideLength;
        int col = i % sideLength;

        glm::vec2 position{ origin.x + col * spacing, origin.y + row * spacing};
        glm::vec2 jitter{ jitterDistribution(rng), jitterDistribution(rng) };

        fluidData.Positions[i] = position + jitterScale * jitter;

    }

    FluidData = std::move(fluidData);

    ReinitGPUBuffers = true;
}

void PhysicsData2D::OrganiseBoundaryParticles()
{
    float d = FluidParameters.ParticleSpacing;
    float offset = d / 2;

    BoundingBox2D domain = BoundaryParameters.ParticleDomain;
    
    BoundingBox2D surfaceToSample = BoundingBox2D(domain.min() - glm::vec2{ offset, offset }, domain.max() + glm::vec2{ offset, offset });

    BoundaryData.clear();

    int nx = std::max(1, (int)std::round(surfaceToSample.width() / d));
    int ny = std::max(1, (int)std::round(surfaceToSample.height() / d));

    float dx = surfaceToSample.width() / nx;
    float dy = surfaceToSample.height() / ny;

    BoundaryData.reserve(2 * (nx + 1) + 2 * (ny - 1));

    for (int i = 0; i <= nx; i++) {
        float x = surfaceToSample.xmin() + i * dx;
        BoundaryData.Positions.push_back({ x, surfaceToSample.ymin() });
        BoundaryData.Positions.push_back({ x, surfaceToSample.ymax() });
    }

    for (int j = 1; j < ny; j++) {
        float y = surfaceToSample.ymin() + j * dy;
        BoundaryData.Positions.push_back({ surfaceToSample.xmin(), y });
        BoundaryData.Positions.push_back({ surfaceToSample.xmax(), y });
    }

    BoundaryParameters.Stale = true;
}

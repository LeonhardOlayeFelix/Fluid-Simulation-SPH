#include "PhysicsData.h"
#include <random>

void PhysicsData::OrganiseFluidParticlesIntoGrid(int count, float spacing)
{
    struct FluidData fluidData;
    fluidData.resize(count);

    int sideLength = (int)std::ceil(std::sqrt((float)count));

    glm::vec2 centre = BoundaryParameters.ParticleDomain.centre();
    float gridWidth = (sideLength - 1) * spacing;
    glm::vec2 origin = centre - glm::vec2(gridWidth / 2.0f);

    for (int i = 0; i < count; i++) {
        int row = i / sideLength;
        int col = i % sideLength;

        glm::vec2 position{ origin.x + col * spacing, origin.y + row * spacing};
        fluidData.Positions[i] = position;

    }

    FluidData = std::move(fluidData);
}

void PhysicsData::OrganiseBoundaryParticles()
{
    float d = FluidParameters.ParticleSpacing;
    float offset = d / 2;

    BoundingBox domain = BoundaryParameters.ParticleDomain;
    
    BoundingBox surfaceToSample = BoundingBox(domain.min() - glm::vec2{ offset, offset }, domain.max() + glm::vec2{ offset, offset });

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

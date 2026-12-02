#pragma once
#include <vector>
#include <glm/glm.hpp>
#include "ParticleData2D.h"
#include "ParameterData2D.h"

struct GPUSSBOIDs {
	unsigned int PositionsID{};
	unsigned int PredictedPositionsID{};
	unsigned int VelocitiesID{};
	unsigned int PredictedVelocitiesID{};
	unsigned int AccelerationsID{};
	unsigned int PressureForceDensitiesID{};
	unsigned int ViscousForceDensitiesID{};
	unsigned int SurfaceTensionForceDensitiesID{};
	unsigned int ColorFieldGradientsID{};
	unsigned int ResultantForceDensitiesID{};
	unsigned int DensitiesID{};
	unsigned int PressuresID{};
};

struct PhysicsData2D
{
	FluidData2D FluidData;
	BoundaryData2D BoundaryData;

	FluidParameters2D FluidParameters;
	BoundaryParameters2D BoundaryParameters;

	GPUSSBOIDs GPUSSBOIds;

	bool ReinitGPUBuffers = false;

    void OrganiseFluidParticles(int count, float spacing);
	void OrganiseBoundaryParticles();



};

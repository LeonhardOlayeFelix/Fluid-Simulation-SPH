#pragma once
#include <vector>
#include <glm/glm.hpp>
#include "ParticleData3D.h"
#include "ParameterData3D.h"
#include "../GPUBuffers.h"

struct PhysicsData3D
{
	FluidData3D FluidData;
	BoundaryData3D BoundaryData;

	FluidParameters3D FluidParameters;
	BoundaryParameters3D BoundaryParameters;

	GPUSSBOIDs GPUSSBOIds;
	bool ReinitGPUBuffers = false;

	void OrganiseFluidParticles(int count, float spacing);
	void OrganiseBoundaryParticles();
};


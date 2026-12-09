#pragma once
#include <vector>
#include <glm/glm.hpp>
#include "ParticleData2D.h"
#include "ParameterData2D.h"
#include "../GPUBuffers.h"

struct PhysicsData2D
{
	FluidData2D FluidData;
	BoundaryData2D BoundaryData;

	FluidParameters2D FluidParameters;
	BoundaryParameters2D BoundaryParameters;

	GPUSSBOIDs GPUSSBOIds;
	bool ReinitGPUBuffers = false;
	bool UseComputeShader = true;


    void OrganiseFluidParticles(int count, float spacing);
	void OrganiseBoundaryParticles();



};

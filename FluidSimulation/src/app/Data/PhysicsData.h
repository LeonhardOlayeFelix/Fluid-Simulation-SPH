#pragma once
#include <vector>
#include <glm/glm.hpp>
#include "ParticleData.h"
#include "ParameterData.h"

struct PhysicsData
{
	FluidData FluidData;
	BoundaryData BoundaryData;

	FluidParameters FluidParameters;
	BoundaryParameters BoundaryParameters;

    void OrganiseFluidParticles(int count, float spacing);
	void OrganiseBoundaryParticles();

};

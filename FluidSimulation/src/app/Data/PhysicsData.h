#pragma once
#include <vector>
#include <glm/glm.hpp>
#include "FluidParticle.h"
#include "ParameterData.h"

struct PhysicsData
{
	FluidArrays FluidData;
	BoundaryArrays BoundaryData;

	FluidParameters FluidParameters;
	BoundaryParameters BoundaryParameters;

    void OrganiseFluidParticlesIntoGrid(int count, float spacing);
	void OrganiseBoundaryParticles();

};

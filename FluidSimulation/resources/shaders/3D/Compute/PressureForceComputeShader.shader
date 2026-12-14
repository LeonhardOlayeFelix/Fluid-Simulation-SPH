#shader compute
#version 450 core

layout (local_size_x = 64, local_size_y = 1, local_size_z = 1) in;

layout(std430, binding = 1) readonly buffer PredictedPositionsBuffer
{
	vec4 predictedPositions[];
};
layout(std430, binding = 5) writeonly buffer PressureForceDensitiesBuffer
{
	vec4 pressureForceDensities[];
};
layout(std430, binding = 10) readonly buffer DensitiesBuffer
{
	float densities[];
};
layout(std430, binding = 11) readonly buffer PressuresBuffer
{
	float pressures[];
};
layout(std430, binding = 12) readonly buffer BoundaryPositionsBuffer
{
	vec4 boundaryPositions[];
};
layout(std430, binding = 24) readonly buffer BoundaryCellCounts
{
	uint boundaryCount[];
};
layout(std430, binding = 27) readonly buffer BoundaryCellStart
{
	uint boundaryStart[];
};
layout(std430, binding = 29) readonly buffer BoundaryCellSorted
{
	uint boundarySorted[];
};
layout(std430, binding = 21) buffer FluidCellStart
{
	uint start[];
};
layout(std430, binding = 18) buffer FluidCellCounts
{
	uint count[];
};
layout(std430, binding = 23) buffer FluidCellSorted
{
	uint sorted[];
};

const float PI = 3.14159265;

layout(std140, binding = 1) uniform FluidParameters
{
	int   u_InfluencedByBoundaryParticles;
	int   u_InfluencedByGravity;
	int   u_InfluencedBySurfaceTension;
	int   u_InfluencedByPressure;

	int   u_InfluencedByViscousForce;
	int   u_ClampPressure;
	int   u_FluidParticleCount;
	int	  u_BoundaryParticleCount;

	float u_RestDensity;
	float u_ParticleSpacing;
	float u_SmoothingRadius;
	float u_ParticleMass;

	float u_SurfaceTensionThreshold;
	float u_Stiffness;
	float u_Viscosity;
	float u_Gamma1;

	float u_Gamma2;
	float u_TensionCoefficient;
	float u_Gravity;
	float u_TimeStep;
};

float g_h;
float g_h2;
float g_coeff;
vec3 fluidTerm;
vec3 boundaryTerm;

vec3 spikyKernelGradient(vec3 r, float r2, float h, float h2, float coeff)
{
	if (r2 == 0.0 || r2 >= h2) return vec3(0.0);

	float dst = sqrt(r2);
	float diff = h - dst;

	return coeff * diff * diff * (r / dst);
}

void processFluidNeighbour(uint i, uint j)
{
	vec3 r = predictedPositions[i].xyz - predictedPositions[j].xyz;
	float r2 = dot(r, r);

	float symmetrisedPressure = pressures[i] / (densities[i] * densities[i]) + pressures[j] / (densities[j] * densities[j]);

	fluidTerm += symmetrisedPressure * spikyKernelGradient(r, r2, g_h, g_h2, g_coeff);
}

void processBoundaryNeighbour(uint i, uint j)
{
	vec3 r = predictedPositions[i].xyz - boundaryPositions[j].xyz;
	float r2 = dot(r, r);

	boundaryTerm += spikyKernelGradient(r, r2, g_h, g_h2, g_coeff);
}

#include "SpatialHashCell.shader"
#include "FluidNeighborSearch.shader"
#include "BoundaryNeighborSearch.shader"

void main()
{
	uint i = gl_GlobalInvocationID.x;

	if (i >= u_FluidParticleCount) return;

	g_h = u_SmoothingRadius;
	g_h2 = g_h * g_h;
	float h6 = g_h2 * g_h2 * g_h2;
	g_coeff = -45.0 / (PI * h6);
	float particleMass = u_ParticleMass;

	fluidTerm = vec3(0.0);
	forEachFluidNeighbour(i);
	fluidTerm *= particleMass;

	boundaryTerm = vec3(0.0);
	if (u_InfluencedByBoundaryParticles != 0) forEachBoundaryNeighbour(i);
	boundaryTerm *= pressures[i] * 2.0 * particleMass / (densities[i] * densities[i]);

	pressureForceDensities[i] = vec4(densities[i] * (-fluidTerm - u_Gamma2 * boundaryTerm), 0.0);
}

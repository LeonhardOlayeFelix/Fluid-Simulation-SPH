#shader compute
#version 450 core

layout (local_size_x = 64, local_size_y = 1, local_size_z = 1) in;

layout(std430, binding = 1) readonly buffer PredictedPositionsBuffer
{
	vec4 predictedPositions[];
};
layout(std430, binding = 2) readonly buffer VelocitiesBuffer
{
	vec4 velocities[];
};
layout(std430, binding = 6) writeonly buffer ViscousForceDensitiesBuffer
{
	vec4 viscousForceDensities[];
};
layout(std430, binding = 10) readonly buffer DensitiesBuffer
{
	float densities[];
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
vec3 summation;

float viscosityLaplacianKernel3D(float r2, float h, float h2, float coeff)
{
	if (r2 == 0.0 || r2 >= h2) return 0.0;

	float dst = sqrt(r2);
	float diff = h - dst;

	return coeff * diff;
}

void processFluidNeighbour(uint i, uint j)
{
	vec3 r = predictedPositions[i].xyz - predictedPositions[j].xyz;
	float r2 = dot(r, r);

	vec3 symmetrisedVelocity = velocities[j].xyz - velocities[i].xyz;

	summation += symmetrisedVelocity / densities[j] * viscosityLaplacianKernel3D(r2, g_h, g_h2, g_coeff);
}

#include "SpatialHashCell.shader"
#include "FluidNeighborSearch.shader"

void main()
{
	uint i = gl_GlobalInvocationID.x;

	if (i >= u_FluidParticleCount) return;

	if (u_InfluencedByViscousForce == 0)
	{
		viscousForceDensities[i] = vec4(0.0);
		return;
	}

	g_h = u_SmoothingRadius;
	g_h2 = g_h * g_h;
	float h6 = g_h2 * g_h2 * g_h2;
	g_coeff = 45.0 / (PI * h6);
	float particleMass = u_ParticleMass;

	summation = vec3(0.0);
	forEachFluidNeighbour(i);

	viscousForceDensities[i] = vec4(u_Viscosity * particleMass * summation, 0.0);
}

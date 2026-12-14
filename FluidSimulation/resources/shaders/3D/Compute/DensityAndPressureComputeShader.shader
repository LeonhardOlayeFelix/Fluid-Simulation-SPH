#shader compute
#version 450 core

layout (local_size_x = 64, local_size_y = 1, local_size_z = 1) in;

layout(std430, binding = 1) readonly buffer PredictedPositionsBuffer
{
	vec4 predictedPositions[];
};
layout(std430, binding = 10) writeonly buffer DensitiesBuffer
{
	float densities[];
};
layout(std430, binding = 11) writeonly buffer PressuresBuffer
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

float g_h2;
float g_coeff;
float fluidTerm;
float boundaryTerm;

float poly6Kernel(float r2, float h2, float coeff)
{
	if (r2 >= h2) return 0.0;

	float diff = h2 - r2;

	return coeff * diff * diff * diff;
}

void processFluidNeighbour(uint i, uint j)
{
	vec3 d = predictedPositions[i].xyz - predictedPositions[j].xyz;
	float r2 = dot(d, d);

	fluidTerm += poly6Kernel(r2, g_h2, g_coeff);
}

void processBoundaryNeighbour(uint i, uint j)
{
	vec3 d = predictedPositions[i].xyz - boundaryPositions[j].xyz;
	float r2 = dot(d, d);

	boundaryTerm += poly6Kernel(r2, g_h2, g_coeff);
}

#include "SpatialHashCell.shader"
#include "FluidNeighborSearch.shader"
#include "BoundaryNeighborSearch.shader"

void main() 
{
	uint gid = gl_GlobalInvocationID.x;

	if (gid >= u_FluidParticleCount) return;

	float h = u_SmoothingRadius;
	g_h2 = h * h;
	float h9 = g_h2 * g_h2 * g_h2 * g_h2 * h;
	g_coeff = 315.0 / (64.0 * PI * h9);

	fluidTerm = 0.0;
	forEachFluidNeighbour(gid);
	fluidTerm *= u_ParticleMass;

	boundaryTerm = 0.0;
	if (u_InfluencedByBoundaryParticles != 0) forEachBoundaryNeighbour(gid);
	boundaryTerm *= u_ParticleMass;

	float density = fluidTerm + u_Gamma1 * boundaryTerm;

	float pressure = 0.0;

	if (u_InfluencedByPressure != 0)
	{
		pressure = u_Stiffness * (density - u_RestDensity);

		if (u_ClampPressure != 0)
			pressure = max(pressure, 0.0);
	}

	densities[gid] = density;
	pressures[gid] = pressure;
}

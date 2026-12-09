#shader compute
#version 450 core

layout (local_size_x = 64, local_size_y = 1, local_size_z = 1) in;

layout(std430, binding = 12) readonly buffer BoundaryPositionsBuffer
{
	vec4 boundaryPositions[];
};
layout(std430, binding = 16) buffer BoundaryCellEntriesBuffer
{
	uvec2 boundaryCellEntries[];
};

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

uniform int u_PaddedCount;

#include "SpatialHashCell.shader"

void main() 
{
	uint gid = gl_GlobalInvocationID.x;

	if (gid >= u_PaddedCount) return;

	if (gid >= u_BoundaryParticleCount) //padded spot
	{
		boundaryCellEntries[gid].x = 0xFFFFFFFFu;
		boundaryCellEntries[gid].y = gid;
	}
	else //nonPadded spot
	{
		vec3 p = boundaryPositions[gid].xyz;

		int cellX = int(floor(p.x / u_SmoothingRadius));
		int cellY = int(floor(p.y / u_SmoothingRadius));
		int cellZ = int(floor(p.z / u_SmoothingRadius));

		uint key = hashCell(cellX, cellY, cellZ, uint(u_BoundaryParticleCount));

		boundaryCellEntries[gid].x = key;
		boundaryCellEntries[gid].y = gid;
	}
}

#shader compute
#version 450 core

#include "FluidParameters.shader"
#include "SpatialHashCell.shader"

layout (local_size_x = 64, local_size_y = 1, local_size_z = 1) in;

layout(std430, binding = 12) readonly buffer BoundaryPositionsBuffer
{
	vec4 boundaryPositions[];
};
layout(std430, binding = 16) buffer BoundaryCellEntriesBuffer
{
	uvec2 boundaryCellEntries[];
};

uniform int u_PaddedCount;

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

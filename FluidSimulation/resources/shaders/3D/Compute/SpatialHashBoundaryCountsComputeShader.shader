#shader compute
#version 450 core

#include "SpatialHashCell.shader"
#include "FluidParameters.shader"

layout(local_size_x = 64, local_size_y = 1, local_size_z = 1) in;

layout(std430, binding = 12) readonly buffer BoundaryPositionsBuffer
{
	vec4 boundaryPositions[];
};
layout(std430, binding = 24) buffer BoundaryCellCounts
{
	uint boundaryCount[];
};
layout(std430, binding = 25) buffer BoundaryCellKeys
{
	uint boundaryCellKey[];
};
layout(std430, binding = 26) buffer BoundaryCellSlots
{
	uint boundaryCellSlot[];
};

void main()
{
	uint gid = gl_GlobalInvocationID.x;

	if (gid >= u_BoundaryParticleCount) return;

	vec3 p = boundaryPositions[gid].xyz;

	int cellX = int(floor(p.x / u_SmoothingRadius));
	int cellY = int(floor(p.y / u_SmoothingRadius));
	int cellZ = int(floor(p.z / u_SmoothingRadius));

	uint key = hashCell(cellX, cellY, cellZ, uint(u_BoundaryParticleCount));

	uint slot = atomicAdd(boundaryCount[key], 1u);
	boundaryCellSlot[gid] = slot;
	boundaryCellKey[gid] = key;
}

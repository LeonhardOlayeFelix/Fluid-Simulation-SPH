#shader compute
#version 450 core

#include "SpatialHashCell.shader"
#include "FluidParameters.shader"

layout(local_size_x = 64, local_size_y = 1, local_size_z = 1) in;

layout(std430, binding = 1) readonly buffer PredictedPositionsBuffer
{
	vec4 predictedPositions[];
};

layout(std430, binding = 18) buffer FluidCellCounts
{
	uint count[];
};
layout(std430, binding = 19) buffer FluidCellKeys
{
	uint cellKey[];
};
layout(std430, binding = 20) buffer FluidCellSlots
{
	uint cellSlot[];
};

void main()
{
	uint gid = gl_GlobalInvocationID.x;

	if (gid >= u_FluidParticleCount) return;

	vec3 p = predictedPositions[gid].xyz;

	int cellX = int(floor(p.x / u_SmoothingRadius));
	int cellY = int(floor(p.y / u_SmoothingRadius));
	int cellZ = int(floor(p.z / u_SmoothingRadius));

	uint key = hashCell(cellX, cellY, cellZ, uint(u_FluidParticleCount));

	uint slot = atomicAdd(count[key], 1);
	cellSlot[gid] = slot;
	cellKey[gid] = key;

}
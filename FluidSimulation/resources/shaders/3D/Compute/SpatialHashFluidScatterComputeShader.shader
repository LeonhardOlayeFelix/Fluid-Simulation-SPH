#shader compute
#version 450 core

#include "FluidParameters.shader"

layout(local_size_x = 64, local_size_y = 1, local_size_z = 1) in;

layout(std430, binding = 19) buffer FluidCellKeys
{
	uint cellKey[];
};
layout(std430, binding = 20) buffer FluidCellSlots
{
	uint cellSlot[];
};
layout(std430, binding = 21) buffer FluidCellStart
{
	uint start[];
};
layout(std430, binding = 23) buffer FluidCellSorted
{
	uint sorted[];
};

void main()
{
	uint i = gl_GlobalInvocationID.x;

	if (i >= u_FluidParticleCount) return;

	sorted[start[cellKey[i]] + cellSlot[i]] = i;
}
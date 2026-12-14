#shader compute
#version 450 core

#include "FluidParameters.shader"

layout(local_size_x = 64, local_size_y = 1, local_size_z = 1) in;

layout(std430, binding = 25) buffer BoundaryCellKeys
{
	uint boundaryCellKey[];
};
layout(std430, binding = 26) buffer BoundaryCellSlots
{
	uint boundaryCellSlot[];
};
layout(std430, binding = 27) buffer BoundaryCellStart
{
	uint boundaryStart[];
};
layout(std430, binding = 29) buffer BoundaryCellSorted
{
	uint boundarySorted[];
};

void main()
{
	uint i = gl_GlobalInvocationID.x;

	if (i >= u_BoundaryParticleCount) return;

	boundarySorted[boundaryStart[boundaryCellKey[i]] + boundaryCellSlot[i]] = i;
}

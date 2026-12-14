#shader compute
#version 450 core

#include "FluidParameters.shader"

layout(local_size_x = 64, local_size_y = 1, local_size_z = 1) in;

layout(std430, binding = 27) buffer BoundaryCellStart
{
	uint boundaryStart[];
};
layout(std430, binding = 28) buffer BoundaryCellBlockSums
{
	uint boundaryBlockSums[];
};

void main()
{
	uint i = gl_GlobalInvocationID.x;

	if (i >= u_BoundaryParticleCount) return;

	boundaryStart[i] += boundaryBlockSums[i / 1024];
}

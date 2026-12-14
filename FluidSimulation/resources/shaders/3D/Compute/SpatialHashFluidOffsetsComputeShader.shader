#shader compute
#version 450 core

#include "FluidParameters.shader"

layout(local_size_x = 64, local_size_y = 1, local_size_z = 1) in;

layout(std430, binding = 21) buffer FluidCellStart
{
	uint start[];
};

layout(std430, binding = 22) buffer FluidCellBlockSums
{
	uint blockSums[];
};

void main()
{
	uint i = gl_GlobalInvocationID.x;

	if (i >= u_FluidParticleCount) return;

	start[i] += blockSums[i / 1024];

}

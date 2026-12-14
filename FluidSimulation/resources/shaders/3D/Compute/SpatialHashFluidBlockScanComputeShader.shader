#shader compute
#version 450 core

#include "FluidParameters.shader"

layout(local_size_x = 1024, local_size_y = 1, local_size_z = 1) in;

layout(std430, binding = 18) buffer FluidCellCounts
{
	uint count[];
};
layout(std430, binding = 21) buffer FluidCellStart
{
	uint start[];
};
layout(std430, binding = 22) buffer FluidCellBlockSums
{
	uint blockSums[];
};


shared uint temp[1024];

void main()
{
	uint t = gl_LocalInvocationID.x;

	uint i = gl_WorkGroupID.x * 1024 + t;

	if (i < u_FluidParticleCount) 
		temp[t] = count[i];
	else
		temp[t] = 0u;
	barrier();

	for (int offset = 1; offset <= 512; offset*=2)
	{
		uint readValue = 0u;
		if (t >= offset)
			readValue = temp[t - offset];
		barrier();
			temp[t] += readValue;
		barrier();
	}

	if (i < u_FluidParticleCount) 
		start[i] = temp[t] - count[i];

	if (t == 1023)
		blockSums[gl_WorkGroupID.x] = temp[1023];

}
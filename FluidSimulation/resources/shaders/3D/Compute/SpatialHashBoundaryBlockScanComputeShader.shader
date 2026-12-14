#shader compute
#version 450 core

#include "FluidParameters.shader"

layout(local_size_x = 1024, local_size_y = 1, local_size_z = 1) in;

layout(std430, binding = 24) buffer BoundaryCellCounts
{
	uint boundaryCount[];
};
layout(std430, binding = 27) buffer BoundaryCellStart
{
	uint boundaryStart[];
};
layout(std430, binding = 28) buffer BoundaryCellBlockSums
{
	uint boundaryBlockSums[];
};

shared uint temp[1024];

void main()
{
	uint t = gl_LocalInvocationID.x;
	uint i = gl_WorkGroupID.x * 1024 + t;

	if (i < u_BoundaryParticleCount)
		temp[t] = boundaryCount[i];
	else
		temp[t] = 0u;
	barrier();

	for (uint offset = 1; offset <= 512; offset *= 2)
	{
		uint readValue = 0u;
		if (t >= offset)
			readValue = temp[t - offset];
		barrier();
		temp[t] += readValue;
		barrier();
	}

	if (i < u_BoundaryParticleCount)
		boundaryStart[i] = temp[t] - boundaryCount[i];

	if (t == 1023)
		boundaryBlockSums[gl_WorkGroupID.x] = temp[1023];
}

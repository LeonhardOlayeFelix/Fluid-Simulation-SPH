#shader compute
#version 450 core

#include "FluidParameters.shader"

layout(local_size_x = 1024, local_size_y = 1, local_size_z = 1) in;

layout(std430, binding = 28) buffer BoundaryCellBlockSums
{
	uint boundaryBlockSums[];
};

shared uint temp[1024];

void main()
{
	uint t = gl_LocalInvocationID.x;

	uint numBlocks = (u_BoundaryParticleCount + 1023) / 1024;

	if (t < numBlocks)
		temp[t] = boundaryBlockSums[t];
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

	if (t < numBlocks)
		boundaryBlockSums[t] = temp[t] - boundaryBlockSums[t];
}

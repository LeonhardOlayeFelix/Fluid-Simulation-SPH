#shader compute
#version 450 core

layout (local_size_x = 64, local_size_y = 1, local_size_z = 1) in;

layout(std430, binding = 1) buffer PredictedPositionsBuffer
{
	vec2 predictedPositions[];
};
layout(std430, binding = 14) buffer FluidCellEntriesBuffer
{
	uvec2 fluidCellEntries[];
};

layout(std140, binding = 1) uniform FluidParameters
{
	int   u_InfluencedByBoundaryParticles;
	int   u_InfluencedByGravity;
	int   u_InfluencedBySurfaceTension;
	int   u_InfluencedByPressure;

	int   u_InfluencedByViscousForce;
	int   u_ClampPressure;
	int   u_FluidParticleCount;
	int	  u_BoundaryParticleCount;

	float u_RestDensity;
	float u_ParticleSpacing;
	float u_SmoothingRadius;
	float u_ParticleMass;

	float u_SurfaceTensionThreshold;
	float u_Stiffness;
	float u_Viscosity;
	float u_Gamma1;

	float u_Gamma2;
	float u_TensionCoefficient;
	float u_Gravity;
	float u_TimeStep;
};

uniform int u_PaddedCount;

uint hashCell(int x, int y, uint n);

void main() 
{
	uint gid = gl_GlobalInvocationID.x;

	if (gid >= u_PaddedCount) return;

	if (gid >= u_FluidParticleCount) //padded spot
	{
		fluidCellEntries[gid].x = 0xFFFFFFFFu;
		fluidCellEntries[gid].y = gid;
	}
	else //nonPadded spot
	{
		int cellX = int(floor(predictedPositions[gid].x / u_SmoothingRadius));
		int cellY = int(floor(predictedPositions[gid].y / u_SmoothingRadius));

		uint key = hashCell(cellX, cellY, uint(u_FluidParticleCount));

		fluidCellEntries[gid].x = key;
		fluidCellEntries[gid].y = gid;
	}
}

uint hashCell(int x, int y, uint n) {
	uint p1 = 73856093u;
	uint p2 = 19349663u;

	uint key = (uint(x) * p1) ^ (uint(y) * p2);

	return key % n;
}

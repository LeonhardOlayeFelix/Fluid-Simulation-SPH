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
layout(std430, binding = 15) buffer FluidCellStartsBuffer
{
	uint fluidCellStarts[];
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

void main() 
{
	uint gid = gl_GlobalInvocationID.x;

	if (gid >= u_FluidParticleCount) return;

	if (gid == 0 || fluidCellEntries[gid].x != fluidCellEntries[gid - 1].x)
	{
		fluidCellStarts[fluidCellEntries[gid].x] = gid;
	}
}

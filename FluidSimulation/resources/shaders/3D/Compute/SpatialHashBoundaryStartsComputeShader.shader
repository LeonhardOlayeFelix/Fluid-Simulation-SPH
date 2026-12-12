#shader compute
#version 450 core

layout (local_size_x = 64, local_size_y = 1, local_size_z = 1) in;

layout(std430, binding = 16) buffer BoundaryCellEntriesBuffer
{
	uvec2 boundaryCellEntries[];
};
layout(std430, binding = 17) buffer BoundaryCellStartsBuffer
{
	uint boundaryCellStarts[];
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

	if (gid >= u_BoundaryParticleCount) return;

	if (gid == 0 || boundaryCellEntries[gid].x != boundaryCellEntries[gid - 1].x)
	{
		boundaryCellStarts[boundaryCellEntries[gid].x] = gid;
	}
}

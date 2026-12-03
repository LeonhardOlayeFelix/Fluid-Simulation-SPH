#shader compute
#version 450 core

layout (local_size_x = 64, local_size_y = 1, local_size_z = 1) in;

layout(std430, binding = 0) readonly buffer PositionsBuffer
{
	vec2 positions[];
};
layout(std430, binding = 1) buffer PredictedPositionsBuffer
{
	vec2 predictedPositions[];
};
layout(std430, binding = 2) readonly buffer VelocitiesBuffer
{
	vec2 velocities[];
};
layout(std430, binding = 3) buffer PredictedVelocitiesBuffer
{
	vec2 predictedVelocities[];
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

	predictedVelocities[gid] = velocities[gid] + u_TimeStep * vec2(0, u_Gravity);
	predictedPositions[gid] = positions[gid] + u_TimeStep * predictedVelocities[gid];

}

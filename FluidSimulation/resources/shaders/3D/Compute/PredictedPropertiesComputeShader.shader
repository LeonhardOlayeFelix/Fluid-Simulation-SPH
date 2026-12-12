#shader compute
#version 450 core

layout (local_size_x = 64, local_size_y = 1, local_size_z = 1) in;

layout(std430, binding = 0) readonly buffer PositionsBuffer
{
	vec4 positions[];
};
layout(std430, binding = 1) buffer PredictedPositionsBuffer
{
	vec4 predictedPositions[];
};
layout(std430, binding = 2) readonly buffer VelocitiesBuffer
{
	vec4 velocities[];
};
layout(std430, binding = 3) buffer PredictedVelocitiesBuffer
{
	vec4 predictedVelocities[];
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

	vec3 predictedVelocity = velocities[gid].xyz + u_TimeStep * vec3(0.0, u_Gravity, 0.0);
	vec3 predictedPosition = positions[gid].xyz + u_TimeStep * predictedVelocity;

	predictedVelocities[gid] = vec4(predictedVelocity, 0.0);
	predictedPositions[gid] = vec4(predictedPosition, 0.0);
}

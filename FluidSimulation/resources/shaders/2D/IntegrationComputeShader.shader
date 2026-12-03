#shader compute
#version 450 core

layout (local_size_x = 64, local_size_y = 1, local_size_z = 1) in;

layout(std430, binding = 0) buffer PositionsBuffer
{
	vec2 positions[];
};
layout(std430, binding = 2) buffer VelocitiesBuffer
{
	vec2 velocities[];
};
layout(std430, binding = 3) readonly buffer PredictedVelocitiesBuffer
{
	vec2 predictedVelocities[];
};
layout(std430, binding = 4) writeonly buffer AccelerationsBuffer
{
	vec2 accelerations[];
};
layout(std430, binding = 5) readonly buffer PressureForceDensitiesBuffer
{
	vec2 pressureForceDensities[];
};
layout(std430, binding = 6) readonly buffer ViscousForceDensitiesBuffer
{
	vec2 viscousForceDensities[];
};
layout(std430, binding = 7) readonly buffer SurfaceTensionForceDensitiesBuffer
{
	vec2 surfaceTensionForceDensities[];
};
layout(std430, binding = 9) writeonly buffer ResultantForceDensitiesBuffer
{
	vec2 resultantForceDensities[];
};
layout(std430, binding = 10) readonly buffer DensitiesBuffer
{
	float densities[];
};
layout(std430, binding = 13) buffer StatisticsBuffer
{
	uint maxForceNorm2;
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

uniform vec2 u_DomainMin;
uniform vec2 u_DomainMax;
uniform float u_FluidParticleRadius;
uniform float u_CollisionDampingFactor;

void main()
{
	uint i = gl_GlobalInvocationID.x;

	if (i >= u_FluidParticleCount) return;

	float dt = u_TimeStep;

	vec2 f_i = pressureForceDensities[i] + viscousForceDensities[i] + surfaceTensionForceDensities[i];
	resultantForceDensities[i] = f_i;

	vec2 acceleration = f_i / densities[i]; 
	accelerations[i] = acceleration;

	vec2 velocity = predictedVelocities[i] + dt * acceleration;
	vec2 position = positions[i] + dt * velocity;

	atomicMax(maxForceNorm2, floatBitsToUint(dot(f_i, f_i)));

	// boundary collision
	if (position.y - u_FluidParticleRadius <= u_DomainMin.y)
	{
		position.y = u_FluidParticleRadius + u_DomainMin.y;
		velocity.y = -velocity.y * u_CollisionDampingFactor;
	}
	else if (position.y + u_FluidParticleRadius >= u_DomainMax.y)
	{
		position.y = u_DomainMax.y - u_FluidParticleRadius;
		velocity.y = -velocity.y * u_CollisionDampingFactor;
	}

	if (position.x - u_FluidParticleRadius <= u_DomainMin.x)
	{
		position.x = u_FluidParticleRadius + u_DomainMin.x;
		velocity.x = -velocity.x * u_CollisionDampingFactor;
	}
	else if (position.x + u_FluidParticleRadius >= u_DomainMax.x)
	{
		position.x = u_DomainMax.x - u_FluidParticleRadius;
		velocity.x = -velocity.x * u_CollisionDampingFactor;
	}

	velocities[i] = velocity;
	positions[i] = position;
}
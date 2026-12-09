#shader compute
#version 450 core

layout (local_size_x = 64, local_size_y = 1, local_size_z = 1) in;

layout(std430, binding = 0) buffer PositionsBuffer
{
	vec4 positions[];
};
layout(std430, binding = 2) buffer VelocitiesBuffer
{
	vec4 velocities[];
};
layout(std430, binding = 3) readonly buffer PredictedVelocitiesBuffer
{
	vec4 predictedVelocities[];
};
layout(std430, binding = 4) writeonly buffer AccelerationsBuffer
{
	vec4 accelerations[];
};
layout(std430, binding = 5) readonly buffer PressureForceDensitiesBuffer
{
	vec4 pressureForceDensities[];
};
layout(std430, binding = 6) readonly buffer ViscousForceDensitiesBuffer
{
	vec4 viscousForceDensities[];
};
layout(std430, binding = 7) readonly buffer SurfaceTensionForceDensitiesBuffer
{
	vec4 surfaceTensionForceDensities[];
};
layout(std430, binding = 9) writeonly buffer ResultantForceDensitiesBuffer
{
	vec4 resultantForceDensities[];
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

uniform vec3 u_DomainMin;
uniform vec3 u_DomainMax;
uniform float u_FluidParticleRadius;
uniform float u_CollisionDampingFactor;

void main()
{
	uint i = gl_GlobalInvocationID.x;

	if (i >= u_FluidParticleCount) return;

	float dt = u_TimeStep;

	vec3 f_i = pressureForceDensities[i].xyz + viscousForceDensities[i].xyz + surfaceTensionForceDensities[i].xyz;
	resultantForceDensities[i] = vec4(f_i, 0.0);

	vec3 acceleration = f_i / densities[i];
	accelerations[i] = vec4(acceleration, 0.0);

	vec3 velocity = predictedVelocities[i].xyz + dt * acceleration;
	vec3 position = positions[i].xyz + dt * velocity;

	atomicMax(maxForceNorm2, floatBitsToUint(dot(f_i, f_i)));

	// boundary collision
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

	if (position.z - u_FluidParticleRadius <= u_DomainMin.z)
	{
		position.z = u_FluidParticleRadius + u_DomainMin.z;
		velocity.z = -velocity.z * u_CollisionDampingFactor;
	}
	else if (position.z + u_FluidParticleRadius >= u_DomainMax.z)
	{
		position.z = u_DomainMax.z - u_FluidParticleRadius;
		velocity.z = -velocity.z * u_CollisionDampingFactor;
	}

	velocities[i] = vec4(velocity, 0.0);
	positions[i] = vec4(position, 0.0);
}

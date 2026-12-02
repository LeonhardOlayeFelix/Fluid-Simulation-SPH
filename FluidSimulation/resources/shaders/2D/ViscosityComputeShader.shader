#shader compute
#version 450 core

layout (local_size_x = 64, local_size_y = 1, local_size_z = 1) in;

layout(std430, binding = 1) readonly buffer PredictedPositionsBuffer
{
	vec2 predictedPositions[];
};
layout(std430, binding = 2) readonly buffer VelocitiesBuffer
{
	vec2 velocities[];
};
layout(std430, binding = 6) writeonly buffer ViscousForceDensitiesBuffer
{
	vec2 viscousForceDensities[];
};
layout(std430, binding = 10) readonly buffer DensitiesBuffer
{
	float densities[];
};

const float PI = 3.14159265;

layout(std140, binding = 1) uniform FluidParameters
{
	int   u_InfluencedByBoundaryParticles;
	int   u_InfluencedByGravity;
	int   u_InfluencedBySurfaceTension;
	int   u_InfluencedByPressure;

	int   u_InfluencedByViscousForce;
	int   u_ClampPressure;
	int   u_FluidParticleCount;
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
	float u_Padding;
};

float viscosityLaplacianKernel2D(float r2, float h, float h2, float coeff)
{
	if (r2 == 0.0 || r2 >= h2) return 0.0;

	float dst = sqrt(r2);
	float diff = h - dst;

	return coeff * diff;
}

void main()
{
	uint i = gl_GlobalInvocationID.x;

	if (i >= u_FluidParticleCount) return;

	if (u_InfluencedByViscousForce == 0)
	{
		viscousForceDensities[i] = vec2(0.0);
		return;
	}

	float h = u_SmoothingRadius;
	float h2 = h * h;
	float h5 = h2 * h2 * h;
	float coeff = 40.0 / (PI * h5);
	float particleMass = u_ParticleMass;

	vec2 summation = vec2(0.0);

	for (int j = 0; j < u_FluidParticleCount; j++)
	{
		vec2 r = predictedPositions[i] - predictedPositions[j];
		float r2 = dot(r, r);

		vec2 symmetrisedVelocity = velocities[j] - velocities[i];

		summation += symmetrisedVelocity / densities[j] * viscosityLaplacianKernel2D(r2, h, h2, coeff);
	}

	viscousForceDensities[i] = u_Viscosity * particleMass * summation;
}
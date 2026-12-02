#shader compute
#version 450 core

layout (local_size_x = 64, local_size_y = 1, local_size_z = 1) in;

layout(std430, binding = 1) readonly buffer PredictedPositionsBuffer
{
	vec2 predictedPositions[];
};
layout(std430, binding = 5) writeonly buffer PressureForceDensitiesBuffer
{
	vec2 pressureForceDensities[];
};
layout(std430, binding = 10) readonly buffer DensitiesBuffer
{
	float densities[];
};
layout(std430, binding = 11) readonly buffer PressuresBuffer
{
	float pressures[];
};
layout(std430, binding = 12) readonly buffer BoundaryPositionsBuffer
{
	vec2 boundaryPositions[];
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

vec2 spikyKernelGradient(vec2 r, float r2, float h, float h2, float coeff)
{
	if (r2 == 0.0 || r2 >= h2) return vec2(0.0);

	float dst = sqrt(r2);
	float diff = h - dst;

	return coeff * diff * diff * (r / dst);
}

void main()
{
	uint i = gl_GlobalInvocationID.x;

	if (i >= u_FluidParticleCount) return;

	float h = u_SmoothingRadius;
	float h2 = h * h;
	float h5 = h2 * h2 * h;
	float coeff = -30.0 / (PI * h5);
	float particleMass = u_ParticleMass;

	vec2 fluidTerm = vec2(0.0);

	for (int j = 0; j < u_FluidParticleCount; j++)
	{
		vec2 r = predictedPositions[i] - predictedPositions[j];
		float r2 = dot(r, r);

		float symmetrisedPressure = pressures[i] / (densities[i] * densities[i]) + pressures[j] / (densities[j] * densities[j]);

		fluidTerm += symmetrisedPressure * spikyKernelGradient(r, r2, h, h2, coeff);
	}

	fluidTerm *= particleMass;

	vec2 boundaryTerm = vec2(0.0);

	if (u_InfluencedByBoundaryParticles != 0)
	{
		for (int j = 0; j < boundaryPositions.length(); j++)
		{
			vec2 r = predictedPositions[i] - boundaryPositions[j];
			float r2 = dot(r, r);

			boundaryTerm += spikyKernelGradient(r, r2, h, h2, coeff);
		}
	}

	boundaryTerm *= pressures[i] * 2.0 * particleMass / (densities[i] * densities[i]);

	pressureForceDensities[i] = densities[i] * (-fluidTerm - u_Gamma2 * boundaryTerm);
}
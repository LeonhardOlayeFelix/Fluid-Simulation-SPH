#shader compute
#version 450 core

layout (local_size_x = 64, local_size_y = 1, local_size_z = 1) in;

layout(std430, binding = 1) readonly buffer PredictedPositionsBuffer
{
	vec2 predictedPositions[];
};
layout(std430, binding = 7) writeonly buffer SurfaceTensionForceDensitiesBuffer
{
	vec2 surfaceTensionForceDensities[];
};
layout(std430, binding = 8) writeonly buffer ColorFieldGradientsBuffer
{
	vec2 colorFieldGradients[];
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

vec2 poly6KernelGradient(vec2 r, float r2, float h2, float coeff)
{
	if (r2 >= h2) return vec2(0.0);

	float diff = h2 - r2;

	return coeff * diff * diff * r;
}

float poly6KernelLaplacian(float r2, float h2, float coeff)
{
	if (r2 >= h2) return 0.0;

	float diff = h2 - r2;

	return coeff * diff * (h2 - 3.0 * r2);
}

void main()
{
	uint i = gl_GlobalInvocationID.x;

	if (i >= u_FluidParticleCount) return;

	if (u_InfluencedBySurfaceTension == 0)
	{
		surfaceTensionForceDensities[i] = vec2(0.0);
		colorFieldGradients[i] = vec2(0.0);
		return;
	}

	float h = u_SmoothingRadius;
	float h2 = h * h;
	float h8 = h2 * h2 * h2 * h2;
	float gradientCoeff = -24.0 / (PI * h8);
	float laplacianCoeff = -48.0 / (PI * h8);

	vec2 gradientSummation = vec2(0.0);
	float laplacianSummation = 0.0;

	for (int j = 0; j < u_FluidParticleCount; j++)
	{
		vec2 r = predictedPositions[i] - predictedPositions[j];
		float r2 = dot(r, r);

		gradientSummation += (1.0 / densities[j]) * poly6KernelGradient(r, r2, h2, gradientCoeff);
		laplacianSummation += (1.0 / densities[j]) * poly6KernelLaplacian(r2, h2, laplacianCoeff);
	}

	vec2 colorFieldGradient = u_ParticleMass * gradientSummation;
	float colorFieldLaplacian = u_ParticleMass * laplacianSummation;

	vec2 n = colorFieldGradient;

	float l = u_SurfaceTensionThreshold;

	if (dot(n, n) > l * l)
	{
		float kappa = -(colorFieldLaplacian) / length(n);
		surfaceTensionForceDensities[i] = u_TensionCoefficient * kappa * n;
		colorFieldGradients[i] = n;
	}
	else
	{
		surfaceTensionForceDensities[i] = vec2(0.0);
		colorFieldGradients[i] = vec2(0.0);
	}
}
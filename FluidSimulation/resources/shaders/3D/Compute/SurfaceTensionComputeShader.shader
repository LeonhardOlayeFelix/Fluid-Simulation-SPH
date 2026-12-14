#shader compute
#version 450 core

layout (local_size_x = 64, local_size_y = 1, local_size_z = 1) in;

layout(std430, binding = 1) readonly buffer PredictedPositionsBuffer
{
	vec4 predictedPositions[];
};
layout(std430, binding = 7) writeonly buffer SurfaceTensionForceDensitiesBuffer
{
	vec4 surfaceTensionForceDensities[];
};
layout(std430, binding = 8) writeonly buffer ColorFieldGradientsBuffer
{
	vec4 colorFieldGradients[];
};
layout(std430, binding = 10) readonly buffer DensitiesBuffer
{
	float densities[];
};
layout(std430, binding = 21) buffer FluidCellStart
{
	uint start[];
};
layout(std430, binding = 18) buffer FluidCellCounts
{
	uint count[];
};
layout(std430, binding = 23) buffer FluidCellSorted
{
	uint sorted[];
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

float g_h2;
float g_gradientCoeff;
float g_laplacianCoeff;
vec3 gradientSummation;
float laplacianSummation;

vec3 poly6KernelGradient(vec3 r, float r2, float h2, float coeff)
{
	if (r2 >= h2) return vec3(0.0);

	float diff = h2 - r2;

	return coeff * diff * diff * r;
}

float poly6KernelLaplacian(float r2, float h2, float coeff)
{
	if (r2 >= h2) return 0.0;

	float diff = h2 - r2;

	return coeff * diff * (3.0 * h2 - 7.0 * r2);
}

void processFluidNeighbour(uint i, uint j)
{
	vec3 r = predictedPositions[i].xyz - predictedPositions[j].xyz;
	float r2 = dot(r, r);

	gradientSummation += (1.0 / densities[j]) * poly6KernelGradient(r, r2, g_h2, g_gradientCoeff);
	laplacianSummation += (1.0 / densities[j]) * poly6KernelLaplacian(r2, g_h2, g_laplacianCoeff);
}

#include "SpatialHashCell.shader"
#include "FluidNeighborSearch.shader"

void main()
{
	uint i = gl_GlobalInvocationID.x;

	if (i >= u_FluidParticleCount) return;

	if (u_InfluencedBySurfaceTension == 0)
	{
		surfaceTensionForceDensities[i] = vec4(0.0);
		colorFieldGradients[i] = vec4(0.0);
		return;
	}

	float h = u_SmoothingRadius;
	g_h2 = h * h;
	float h9 = g_h2 * g_h2 * g_h2 * g_h2 * h;
	g_gradientCoeff = -945.0 / (32.0 * PI * h9);
	g_laplacianCoeff = -945.0 / (32.0 * PI * h9);

	gradientSummation = vec3(0.0);
	laplacianSummation = 0.0;
	forEachFluidNeighbour(i);

	vec3 colorFieldGradient = u_ParticleMass * gradientSummation;
	float colorFieldLaplacian = u_ParticleMass * laplacianSummation;

	vec3 n = colorFieldGradient;

	float l = u_SurfaceTensionThreshold;

	if (dot(n, n) > l * l)
	{
		float kappa = -(colorFieldLaplacian) / length(n);
		surfaceTensionForceDensities[i] = vec4(u_TensionCoefficient * kappa * n, 0.0);
		colorFieldGradients[i] = vec4(n, 0.0);
	}
	else
	{
		surfaceTensionForceDensities[i] = vec4(0.0);
		colorFieldGradients[i] = vec4(0.0);
	}
}

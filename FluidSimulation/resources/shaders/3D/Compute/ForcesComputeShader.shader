#shader compute
#version 450 core

layout (local_size_x = 64, local_size_y = 1, local_size_z = 1) in;

layout(std430, binding = 1) readonly buffer PredictedPositionsBuffer
{
	vec4 predictedPositions[];
};
layout(std430, binding = 2) readonly buffer VelocitiesBuffer
{
	vec4 velocities[];
};
layout(std430, binding = 5) writeonly buffer PressureForceDensitiesBuffer
{
	vec4 pressureForceDensities[];
};
layout(std430, binding = 6) writeonly buffer ViscousForceDensitiesBuffer
{
	vec4 viscousForceDensities[];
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
layout(std430, binding = 11) readonly buffer PressuresBuffer
{
	float pressures[];
};
layout(std430, binding = 12) readonly buffer BoundaryPositionsBuffer
{
	vec4 boundaryPositions[];
};
layout(std430, binding = 18) readonly buffer FluidCellCounts
{
	uint count[];
};
layout(std430, binding = 21) readonly buffer FluidCellStart
{
	uint start[];
};
layout(std430, binding = 23) readonly buffer FluidCellSorted
{
	uint sorted[];
};
layout(std430, binding = 24) readonly buffer BoundaryCellCounts
{
	uint boundaryCount[];
};
layout(std430, binding = 27) readonly buffer BoundaryCellStart
{
	uint boundaryStart[];
};
layout(std430, binding = 29) readonly buffer BoundaryCellSorted
{
	uint boundarySorted[];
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


float g_h;
float g_h2;
float g_spikyGradientCoeff;      
float g_viscosityLaplacianCoeff; 
float g_poly6Coeff;              

vec3  g_positionI;
vec3  g_velocityI;
float g_pressureOverDensity2I;
bool  g_doViscosity;
bool  g_doSurfaceTension;

vec3  pressureSummation;
vec3  boundarySummation;
vec3  viscositySummation;
vec3  colorGradientSummation;
float colorLaplacianSummation;

void processFluidNeighbour(uint i, uint j)
{
	vec3 r = g_positionI - predictedPositions[j].xyz;
	float r2 = dot(r, r);

	float inverseDensityJ = 1.0 / densities[j];

	if (g_doSurfaceTension)
	{
		float poly6Diff = g_h2 - r2;
		colorGradientSummation  += inverseDensityJ * g_poly6Coeff * poly6Diff * poly6Diff * r;
		colorLaplacianSummation += inverseDensityJ * g_poly6Coeff * poly6Diff * (3.0 * g_h2 - 7.0 * r2);
	}

	if (r2 == 0.0) return;

	float dst = sqrt(r2);
	float diff = g_h - dst;

	// pressure (spiky gradient)
	float pressureOverDensity2J = pressures[j] * inverseDensityJ * inverseDensityJ;
	pressureSummation += (g_pressureOverDensity2I + pressureOverDensity2J) * g_spikyGradientCoeff * diff * diff * (r / dst);

	// viscosity (viscosity laplacian)
	if (g_doViscosity)
	{
		viscositySummation += (velocities[j].xyz - g_velocityI) * inverseDensityJ * g_viscosityLaplacianCoeff * diff;
	}
}

void processBoundaryNeighbour(uint i, uint b)
{
	vec3 r = g_positionI - boundaryPositions[b].xyz;
	float r2 = dot(r, r);

	if (r2 == 0.0) return;

	float dst = sqrt(r2);
	float diff = g_h - dst;

	boundarySummation += g_spikyGradientCoeff * diff * diff * (r / dst);
}

#include "SpatialHashCell.shader"
#include "FluidNeighborSearch.shader"
#include "BoundaryNeighborSearch.shader"

void main()
{
	uint i = gl_GlobalInvocationID.x;

	if (i >= u_FluidParticleCount) return;

	g_h = u_SmoothingRadius;
	g_h2 = g_h * g_h;
	float h6 = g_h2 * g_h2 * g_h2;
	float h9 = h6 * g_h2 * g_h;
	g_spikyGradientCoeff = -45.0 / (PI * h6);
	g_viscosityLaplacianCoeff = 45.0 / (PI * h6);
	g_poly6Coeff = -945.0 / (32.0 * PI * h9);

	float particleMass = u_ParticleMass;
	float densityI = densities[i];

	g_positionI = predictedPositions[i].xyz;
	g_velocityI = velocities[i].xyz;
	g_pressureOverDensity2I = pressures[i] / (densityI * densityI);
	g_doViscosity = u_InfluencedByViscousForce != 0;
	g_doSurfaceTension = u_InfluencedBySurfaceTension != 0;

	pressureSummation = vec3(0.0);
	boundarySummation = vec3(0.0);
	viscositySummation = vec3(0.0);
	colorGradientSummation = vec3(0.0);
	colorLaplacianSummation = 0.0;

	forEachFluidNeighbour(i);

	if (u_InfluencedByBoundaryParticles != 0) forEachBoundaryNeighbour(i);

	// pressure
	vec3 fluidTerm = particleMass * pressureSummation;
	vec3 boundaryTerm = boundarySummation * pressures[i] * 2.0 * particleMass / (densityI * densityI);
	pressureForceDensities[i] = vec4(densityI * (-fluidTerm - u_Gamma2 * boundaryTerm), 0.0);

	// viscosity
	viscousForceDensities[i] = g_doViscosity ? vec4(u_Viscosity * particleMass * viscositySummation, 0.0) : vec4(0.0);

	// surface tension
	vec3 n = particleMass * colorGradientSummation;
	float colorFieldLaplacian = particleMass * colorLaplacianSummation;
	float l = u_SurfaceTensionThreshold;

	if (g_doSurfaceTension && dot(n, n) > l * l)
	{
		float kappa = -colorFieldLaplacian / length(n);
		surfaceTensionForceDensities[i] = vec4(u_TensionCoefficient * kappa * n, 0.0);
		colorFieldGradients[i] = vec4(n, 0.0);
	}
	else
	{
		surfaceTensionForceDensities[i] = vec4(0.0);
		colorFieldGradients[i] = vec4(0.0);
	}
}

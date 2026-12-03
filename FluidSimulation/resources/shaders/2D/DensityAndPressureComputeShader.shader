#shader compute
#version 450 core

layout (local_size_x = 64, local_size_y = 1, local_size_z = 1) in;

layout(std430, binding = 1) buffer PredictedPositionsBuffer
{
	vec2 predictedPositions[];
};
layout(std430, binding = 10) buffer DensitiesBuffer
{
	float densities[];
};
layout(std430, binding = 12) buffer BoundaryPositionsBuffer
{
	vec2 boundaryPositions[];
};
layout(std430, binding = 11) buffer PressuresBuffer
{
	float pressures[];
};
layout(std430, binding = 14) buffer FluidCellEntriesBuffer
{
	uvec2 fluidCellEntries[];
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

float poly6Kernel(float r2, float h2, float coeff);

void main() 
{
	uint gid = gl_GlobalInvocationID.x;

	if (gid >= u_FluidParticleCount) return;

	float h = u_SmoothingRadius;
	float h2 = h * h;
	float h8 = h2 * h2 * h2 * h2;
	float coeff = 4.0f / (PI * h8);

	float fluidTerm = 0;

	for (int i = 0; i < u_FluidParticleCount; i++)
	{
		vec2 d = predictedPositions[gid] - predictedPositions[i];

		float r2 = dot(d, d);

		fluidTerm += poly6Kernel(r2, h2, coeff);
	}

	fluidTerm *= u_ParticleMass;

	float boundaryTerm = 0;

	if (u_InfluencedByBoundaryParticles != 0)
	{
		for (int i = 0; i < boundaryPositions.length(); i++)
		{
			vec2 d = predictedPositions[gid] - boundaryPositions[i];

			float r2 = dot(d, d);

			boundaryTerm += poly6Kernel(r2, h2, coeff);
		}
	}

	boundaryTerm *= u_ParticleMass;

	float density = fluidTerm + u_Gamma1 * boundaryTerm;

	float pressure = 0.0;

	if (u_InfluencedByPressure != 0)
	{
		pressure = u_Stiffness * (density - u_RestDensity);

		if (u_ClampPressure != 0)
			pressure = max(pressure, 0.0);
	}

	densities[gid] = density;
	pressures[gid] = pressure;
}

float poly6Kernel(float r2, float h2, float coeff)
{
	if (r2 >= h2) return 0.0f;

	float diff = h2 - r2;

	return coeff * diff * diff * diff;
}

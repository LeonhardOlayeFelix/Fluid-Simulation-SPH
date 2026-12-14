#shader vertex
#version 450 core

layout (std430, binding = 0) readonly buffer PositionsBuffer
{
	vec4 positions[];
};

vec3 particlePosition(int id) 
{ 
	return positions[id].xyz; 
}

#include "SphereImpostorVertex.Shader"

#shader fragment
#version 450 core

layout(std430, binding = 10) readonly buffer DensitiesBuffer
{
	float densities[];
};

#include "FluidParametersGPU.Shader"

uniform vec3 u_ParticleColor;
uniform float u_MaxDensityDeviation;

vec3 particleColor(int id)
{
	float densityDeviation = (densities[id] - u_RestDensity) / u_RestDensity;

	float t = clamp(densityDeviation / u_MaxDensityDeviation, -1.0, 1.0);

	vec3 underDense = vec3(0.10, 0.80, 0.20);
	vec3 atRest     = vec3(1.00, 1.00, 1.00);
	vec3 overDense  = vec3(0.90, 0.10, 0.10);

	return t < 0.0 ? mix(atRest, underDense, -t) : mix(atRest, overDense, t);
}

#include "SphereImpostorFragment.shader"
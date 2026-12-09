#shader vertex
#version 450 core

layout(std430, binding = 0) readonly buffer PositionsBuffer
{
	vec4 positions[];
};

vec3 instancePosition(int id) { return positions[id].xyz; }

#include "SphereImpostorVertex.shader"

#shader fragment
#version 450 core

layout(std430, binding = 8) readonly buffer ColorFieldGradientsBuffer
{
	vec4 colorFieldGradients[];
};

uniform vec3 u_ParticleColor;
uniform vec3 u_SurfaceParticleColor;
uniform float u_SurfaceTensionThreshold;

vec3 particleColor(int id)
{
	vec3 n = colorFieldGradients[id].xyz;

	return dot(n, n) > u_SurfaceTensionThreshold * u_SurfaceTensionThreshold ? u_SurfaceParticleColor : u_ParticleColor;
}

#include "SphereImpostorFragment.shader"

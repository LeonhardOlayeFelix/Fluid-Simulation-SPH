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

layout(std430, binding = 2) readonly buffer VelocitiesBuffer
{
	vec4 velocities[];
};

uniform float u_MaxVelocitySize;

vec3 particleColor(int id)
{
	float t = clamp(length(velocities[id].xyz) / u_MaxVelocitySize, 0.0, 1.0);

	vec3 slow = vec3(0.05, 0.20, 0.55);
	vec3 mid  = vec3(0.10, 0.70, 0.90);
	vec3 fast = vec3(0.95, 0.98, 1.00);

	return t < 0.5 ? mix(slow, mid, t * 2.0) : mix(mid, fast, (t - 0.5) * 2.0);
}

#include "SphereImpostorFragment.shader"

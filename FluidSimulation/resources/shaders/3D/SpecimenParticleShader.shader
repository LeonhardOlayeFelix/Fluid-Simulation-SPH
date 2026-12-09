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

layout(std430, binding = 0) readonly buffer PositionsBuffer
{
	vec4 positions[];
};

uniform int u_SpecimenIndex;
uniform int u_HighlightNeighbors;
uniform vec3 u_ParticleColor;
uniform vec3 u_SpecimenColor;
uniform vec3 u_NeighborColor;
uniform float u_SmoothingRadiusSquared;

vec3 particleColor(int id)
{
	if (id == u_SpecimenIndex) return u_SpecimenColor;

	if (u_HighlightNeighbors != 0)
	{
		vec3 r = positions[id].xyz - positions[u_SpecimenIndex].xyz;
		if (dot(r, r) < u_SmoothingRadiusSquared) return u_NeighborColor;
	}

	return u_ParticleColor;
}

#include "SphereImpostorFragment.shader"

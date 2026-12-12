#shader vertex
#version 450 core

layout(std430, binding = 0) readonly buffer PositionsBuffer
{
	vec4 positions[];
};

vec3 particlePosition(int id) 
{ 
	return positions[id].xyz; 
}

#include "SphereImpostorVertex.shader"

#shader fragment
#version 450 core

uniform vec3 u_ParticleColor;

vec3 particleColor(int id)
{
	return u_ParticleColor;
}

#include "SphereImpostorFragment.shader"

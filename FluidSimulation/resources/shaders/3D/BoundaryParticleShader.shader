#shader vertex
#version 450 core

layout(std430, binding = 12) readonly buffer BoundaryPositionsBuffer
{
	vec4 boundaryPositions[];
};

vec3 particlePosition(int id) 
{ 
	return boundaryPositions[id].xyz; 
}

#include "SphereImpostorVertex.shader"

#shader fragment
#version 450 core

vec3 particleColor(int id)
{
	return vec3(0.55);
}

#include "SphereImpostorFragment.shader"

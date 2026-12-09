#shader vertex
#version 450 core

#include "Matrices3D.shader"

uniform vec3 u_DomainMin;
uniform vec3 u_DomainMax;

// the 12 edges of a unit cube as 24 line endpoints, drawn with glDrawArrays(GL_LINES, 0, 24)
const vec3 corners[24] = vec3[](
	vec3(0,0,0), vec3(1,0,0),   vec3(1,0,0), vec3(1,0,1),   vec3(1,0,1), vec3(0,0,1),   vec3(0,0,1), vec3(0,0,0),
	vec3(0,1,0), vec3(1,1,0),   vec3(1,1,0), vec3(1,1,1),   vec3(1,1,1), vec3(0,1,1),   vec3(0,1,1), vec3(0,1,0),
	vec3(0,0,0), vec3(0,1,0),   vec3(1,0,0), vec3(1,1,0),   vec3(1,0,1), vec3(1,1,1),   vec3(0,0,1), vec3(0,1,1)
);

void main()
{
	vec3 position = u_DomainMin + corners[gl_VertexID] * (u_DomainMax - u_DomainMin);

	gl_Position = u_Projection * u_View * vec4(position, 1.0);
}

#shader fragment
#version 450 core

out vec4 FragColor;

void main()
{
	FragColor = vec4(0.85, 0.85, 0.85, 1.0);
}

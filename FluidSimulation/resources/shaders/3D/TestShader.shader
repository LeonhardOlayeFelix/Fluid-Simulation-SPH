#shader vertex
#version 450 core

layout(location = 0) in vec3 a_Position;
layout(location = 1) in vec3 a_Normal;
layout(location = 2) in vec2 a_TexCoords;

layout (std140, binding = 1) uniform Matrices
{
	mat4 u_View;
    mat4 u_Proj;
};

uniform mat4 u_Model;

out vec3 v_Position;
out vec3 v_Normal;

void main()
{
	gl_Position = u_Proj * u_View * u_Model * vec4(a_Position, 1.0f);
	v_Position = a_Position;
	v_Normal = a_Normal;
}

#shader fragment
#version 450 core

layout(location = 0) out vec4 color;

in vec3 v_Position;
in vec3 v_Normal;

void main()
{

	color = vec4(v_Normal, 1.0f);
}
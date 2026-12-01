#shader vertex
#version 450 core

layout(location = 0) in vec3 a_Position;
layout(location = 1) in vec2 a_TexCoords;

uniform mat4 u_Model;

out vec2 v_TexCoords;

layout (std140, binding = 0) uniform Matrices
{
    mat4 u_Proj;
};

void main()
{
	v_TexCoords = a_TexCoords;
	gl_Position = u_Proj * u_Model * vec4(a_Position, 1.0f);
}

#shader fragment
#version 450 core

layout(location = 0) out vec4 color;

in vec2 v_TexCoords;

uniform sampler2D u_Tex;

void main()
{
	vec3 texCol = texture(u_Tex, v_TexCoords).rgb;
	color = vec4(texCol, 1.0);
}
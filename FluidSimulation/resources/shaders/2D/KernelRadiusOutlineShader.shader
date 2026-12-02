#shader vertex
#version 450 core

layout(location = 0) in vec3 a_Position;
layout(location = 1) in vec2 a_TexCoord;

layout (std140, binding = 0) uniform Matrices
{
    mat4 u_Proj;
};

layout(std430, binding = 0) readonly buffer PositionsBuffer
{
    vec2 positions[];
};

uniform int u_SpecimenIndex;
uniform int u_H;

out vec3 v_Position;

void main()
{
	vec2 position = positions[u_SpecimenIndex];



	gl_Position = u_Proj * vec4(a_Position * vec3(u_H, u_H, 1.0) + vec3(position.x, position.y, 0.0), 1.0f);
	v_Position = a_Position;
}

#shader fragment
#version 450 core

layout(location = 0) out vec4 color;

in vec3 v_Position;

float poly6Alpha(float d)
{
	float d2 = d * d;
	float c = (1 - d2);
	return c * c * c;
}

void main()
{
	float len = length(v_Position);

	if (0.95 < len  && len < 1)
		color = vec4(0.0, 1.0, 0.0, 1.0);
	else
		discard;
}
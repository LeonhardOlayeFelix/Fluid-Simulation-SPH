#shader vertex
#version 450 core

layout(location = 0) in vec3 a_Position;
layout(location = 1) in vec2 a_TexCoord;

layout(std430, binding = 0) readonly buffer PositionsBuffer
{
	vec2 positions[];
};

layout(std430, binding = 9) readonly buffer ResultantForceDensitiesBuffer
{
	vec2 resultantForceDensities[];
};

layout (std140, binding = 0) uniform Matrices
{
    mat4 u_Proj;
};

layout(std430, binding = 13) readonly buffer StatisticsBuffer
{
	uint maxForceNorm2;
};

uniform float u_ArrowLengthMax;
uniform float u_ArrowWidth;
uniform bool u_NegateDirection;

void main()
{
	vec3 translation = vec3(positions[gl_InstanceID], 0.0);
	vec3 gradient = vec3(resultantForceDensities[gl_InstanceID], 0.0);

	if (dot(gradient, gradient) < 1e-12f) 
	{
		gl_Position = vec4(0.0);
		return;
	}

	float maxForceSize = sqrt(uintBitsToFloat(maxForceNorm2));

	float length = u_ArrowLengthMax * length(gradient) / maxForceSize;

	vec3 scale = vec3(length / 2, u_ArrowWidth / 2, 0);

	vec3 localTranslation = vec3(length / 2, 0, 0);

	float theta = atan(gradient.y, gradient.x) + (u_NegateDirection ? 3.14159 : 0);
	float c = cos(theta);
	float s = sin(theta);
	mat3 rotation = mat3(c, s, 0.0, -s, c, 0.0, 0.0, 0.0, 1.0);

	vec3 position = rotation * (scale * a_Position + localTranslation) + translation;

	gl_Position = u_Proj * vec4(position, 1.0f);
}

#shader fragment
#version 450 core

layout(location = 0) out vec4 color;

void main()
{
	color = vec4(0.0f, 1.0f, 0.0f, 1.0f);
}

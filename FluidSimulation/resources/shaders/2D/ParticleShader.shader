#shader vertex
#version 450 core

layout(location = 0) in vec3 a_Position;

layout(std430, binding = 0) readonly buffer PositionsBuffer
{
	vec2 positions[];
};

layout (std140, binding = 0) uniform Matrices
{
    mat4 u_Proj;
};

uniform float u_BallRadius;

flat out int v_InstanceId;

void main()
{
	gl_Position = u_Proj * vec4(u_BallRadius * a_Position.xy + positions[gl_InstanceID], 0.0, 1.0);

	v_InstanceId = gl_InstanceID;
}

#shader fragment
#version 450 core

layout(location = 0) out vec4 color;

uniform int u_SpecimenIndex;

flat in int v_InstanceId;

void main()
{
	if (v_InstanceId == u_SpecimenIndex)
	{
		color = vec4(1.0f, 0.0f, 0.0f, 1.0f);
	}
	else
	{
		color = vec4(1.0f, 1.0f, 0.0f, 1.0f);
	}
}
#shader compute
#version 450 core

layout (local_size_x = 64, local_size_y = 1, local_size_z = 1) in;
layout(rgba32f, binding = 0) uniform image2D imgOutput;

layout(std430, binding = 0) buffer PositionsBuffer
{
	vec2 positions[];
};

uniform float u_Time;
uniform int u_FluidParticleCount;


void main() 
{
	uint gid = gl_GlobalInvocationID.x;

	vec2 p = positions[ gid ];

	vec2 pp = p + u_Time * vec2(1.0, 1.0);

	positions[ gid ] = pp;

}

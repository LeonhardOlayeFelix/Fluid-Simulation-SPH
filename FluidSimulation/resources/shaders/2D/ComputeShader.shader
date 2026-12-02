#shader compute
#version 450 core

layout (local_size_x = 1, local_size_y = 1, local_size_z = 1) in;
layout(rgba32f, binding = 0) uniform image2D imgOutput;

uniform float u_Time;

void main() 
{
	vec4 value = vec4(0.0, 0.0, 0.0, 1.0);
	ivec2 texelCoord = ivec2(gl_GlobalInvocationID.xy);

	float speed = 100;
	float width = 1000;

    value.x = mod(float(texelCoord.x) + u_Time * speed, width) / (gl_NumWorkGroups.x);
    value.y = float(texelCoord.y)/(gl_NumWorkGroups.y);

	imageStore(imgOutput, texelCoord, value);
}

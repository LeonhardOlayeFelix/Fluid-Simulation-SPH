#shader vertex
#version 450 core

layout(location = 0) in vec3 a_Position;

layout(std430, binding = 0) readonly buffer PositionsBuffer
{
	vec2 positions[];
};

layout(std430, binding = 8) readonly buffer ColorFieldGradientsBuffer
{
	vec2 colorFieldGradients[];
};

layout (std140, binding = 0) uniform Matrices
{
	mat4 u_Proj;
};

uniform float u_BallRadius;
uniform float u_SurfaceTensionThreshold;

out vec2 v_Local;
flat out int v_IsSurface;

void main()
{
	v_Local = a_Position.xy;
	
	vec2 n = colorFieldGradients[gl_InstanceID];
	float l = u_SurfaceTensionThreshold;


	if (dot(n, n) > l * l)
		v_IsSurface = 1;
	else
		v_IsSurface = 0;

	gl_Position = u_Proj * vec4(u_BallRadius * a_Position.xy + positions[gl_InstanceID], 0.0, 1.0);
}

#shader fragment
#version 450 core

layout(location = 0) out vec4 color;

uniform vec3 u_ParticleColor;
uniform vec3 u_SurfaceParticleColor;

in vec2 v_Local;
flat in int v_IsSurface;

void main()
{
	float d = length(v_Local);

	//anti-aliased circular edge
	float edge = fwidth(d);
	float alpha = 1.0 - smoothstep(0.92 - edge, 0.92, d);
	if (alpha <= 0.0) discard;

	vec3 base;

	if (v_IsSurface == 1)
		base = u_SurfaceParticleColor;
	else
		base = u_ParticleColor;


	//fake sphere shading: brighter towards the upper-left
	float z = sqrt(max(1.0 - d * d, 0.0));
	vec3 normal = normalize(vec3(v_Local, z));
	vec3 lightDir = normalize(vec3(-0.4, 0.5, 0.8));
	float diffuse = 0.55 + 0.45 * max(dot(normal, lightDir), 0.0);

	//small specular highlight
	vec3 halfDir = normalize(lightDir + vec3(0.0, 0.0, 1.0));
	float spec = pow(max(dot(normal, halfDir), 0.0), 40.0) * 0.6;

	//slightly darker rim for definition
	float rim = smoothstep(0.55, 0.92, d);
	vec3 shaded = base * diffuse * (1.0 - 0.25 * rim) + vec3(spec);

	color = vec4(shaded, alpha);
	//color = vec4(1.0, 1.0, 1.0, 1.0);
}
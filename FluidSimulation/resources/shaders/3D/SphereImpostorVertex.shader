#include "Matrices3D.shader"

layout(location = 0) in vec3 a_Position;
layout(location = 1) in vec2 a_TexCoord;

uniform float u_BallRadius;

out vec2 v_UV;
out vec3 v_ViewCentre;
flat out int v_InstanceID;

void main()
{
	vec3 centre = particlePosition(gl_InstanceID);
	vec4 viewCentre = u_View * vec4(centre, 1.0);

	vec4 viewCorner = viewCentre + vec4(a_Position.xy * u_BallRadius, 0.0, 0.0);

	v_UV = a_Position.xy;
	v_ViewCentre = viewCentre.xyz;
	v_InstanceID = gl_InstanceID;

	gl_Position = u_Projection * viewCorner;
}

layout(std140, binding = 2) uniform Matrices3D
{
	mat4 u_View;
	mat4 u_Projection;
};

layout(location = 0) in vec3 aPos;
layout(location = 1) in vec2 aTexCoord;

uniform float u_BallRadius;

out vec2 v_UV;
out vec3 v_ViewCentre;
flat out int v_InstanceID;

void main()
{
	vec3 centre = instancePosition(gl_InstanceID);
	vec4 viewCentre = u_View * vec4(centre, 1.0);

	//billboard.. offset the corner in view space so the quad always faces the camera
	vec4 viewCorner = viewCentre + vec4(aPos.xy * u_BallRadius, 0.0, 0.0);

	v_UV = aPos.xy;
	v_ViewCentre = viewCentre.xyz;
	v_InstanceID = gl_InstanceID;

	gl_Position = u_Projection * viewCorner;
}

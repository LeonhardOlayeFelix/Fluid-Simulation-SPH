#include "Lights.shader"
#include "Matrices3D.shader"

uniform float u_BallRadius;

in vec2 v_UV;
in vec3 v_ViewCentre;
flat in int v_InstanceID;

layout(location = 0) out vec4 FragColor;

void main()
{
	float r2 = dot(v_UV, v_UV);
	if (r2 > 1.0) discard;

	// the point on the pretend unit sphere. disc point (x, y) has z = sqrt(1 - r2). Here, normal = point.
	vec3 normal = vec3(v_UV, sqrt(1.0 - r2));

	// write the depth of point on the pretend r-sphere, so spheres intersect correctly
	vec3 viewPosition = v_ViewCentre + normal * u_BallRadius;
	vec4 clip = u_Projection * vec4(viewPosition, 1.0);
	gl_FragDepth = (clip.z / clip.w) * 0.5 + 0.5;

	// blinn-phong with a light fixed relative to the camera
	vec3 lightDirection = normalize(mat3(u_View) * -u_DirLight1.Direction);
	vec3 viewDirection = vec3(0.0, 0.0, 1.0);
	vec3 halfway = normalize(lightDirection + viewDirection);

	float diffuse = max(dot(normal, lightDirection), 0.0);
	float specular = pow(max(dot(normal, halfway), 0.0), 48.0);

	vec3 color = particleColor(v_InstanceID);

	FragColor = vec4(color * (u_DirLight1.Ambient + u_DirLight1.Diffuse * diffuse) + u_DirLight1.Specular * specular, 1.0);
}

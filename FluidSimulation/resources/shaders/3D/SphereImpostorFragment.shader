layout(std140, binding = 2) uniform Matrices3D
{
	mat4 u_View;
	mat4 u_Projection;
};

uniform float u_BallRadius;

in vec2 v_UV;
in vec3 v_ViewCentre;
flat in int v_InstanceID;

out vec4 FragColor;

void main()
{
	// cut the quad down to a disc
	float r2 = dot(v_UV, v_UV);
	if (r2 > 1.0) discard;

	// the disc point lies on the front of a sphere: z = sqrt(1 - x^2 - y^2)
	vec3 normal = vec3(v_UV, sqrt(1.0 - r2));

	// write the depth of the real sphere surface, so spheres intersect correctly
	vec3 viewPosition = v_ViewCentre + normal * u_BallRadius;
	vec4 clip = u_Projection * vec4(viewPosition, 1.0);
	gl_FragDepth = (clip.z / clip.w) * 0.5 + 0.5;

	// blinn-phong with a light fixed relative to the camera
	vec3 lightDirection = normalize(vec3(0.3, 0.6, 0.75));
	vec3 viewDirection = vec3(0.0, 0.0, 1.0);
	vec3 halfway = normalize(lightDirection + viewDirection);

	float diffuse = max(dot(normal, lightDirection), 0.0);
	float specular = pow(max(dot(normal, halfway), 0.0), 48.0);

	vec3 color = particleColor(v_InstanceID);

	FragColor = vec4(color * (0.25 + 0.75 * diffuse) + 0.25 * specular, 1.0);
}

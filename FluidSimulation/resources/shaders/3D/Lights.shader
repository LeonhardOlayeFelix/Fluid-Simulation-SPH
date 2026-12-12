struct PointLight
{
    vec3 Ambient;   float Near;
    vec3 Diffuse;   float Far;
    vec3 Specular;  float Kc;
    vec3 Position;  float Kl;
    float Kq;
};

struct DirectionalLight
{
    vec3 Ambient;   float Near;
    vec3 Diffuse;   float Far;
    vec3 Specular;
    vec3 Direction;
};

struct SpotLight
{
    vec3 Ambient;   float Near;
    vec3 Diffuse;   float Far;
    vec3 Specular;  float CutOff;
    vec3 Position;  float OuterCutOff;
    vec3 Direction; float Kc;
    float Kl;
    float Kq;
};

struct Material
{
    sampler2D DiffuseMap;
	sampler2D SpecularMap;
	sampler2D NormalMap;
	sampler2D EmissiveMap;
	float Shininess;
	bool Blinn;
};

layout(std140, binding = 3) uniform Lights
{
	DirectionalLight u_DirLight1;
};
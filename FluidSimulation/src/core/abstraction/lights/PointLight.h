#pragma once
#include <array>
#include "Positional.h"
#include "Attenuated.h"

/*
* * * * FOR SHADERS * * * *
struct PointLight
{
    vec3 Ambient;   float Near;
    vec3 Diffuse;   float Far;
    vec3 Specular;  float Kc;
    vec3 Position;  float Kl;
    float Kq;
};
*/

struct PointLightGPU
{
    glm::vec3 Ambient;   float Near;
    glm::vec3 Diffuse;   float Far;
    glm::vec3 Specular;  float Kc;
    glm::vec3 Position;  float Kl;
    float Kq;
    float Padding[3];
};
static_assert(sizeof(PointLightGPU) == 80);

class PointLight : public LightBase, public Positional, public Attenuated
{
public:
	PointLight() = default;
	PointLight(glm::vec3 ambient, glm::vec3 diffuse, glm::vec3 specular, glm::vec3 position, float kc, float kl, float kq) : LightBase(ambient, diffuse, specular), Positional(position), Attenuated(kc, kl, kq){};
    glm::mat4 GetProjectionMatrix(float aspect);
    std::array<glm::mat4, 6> GetViewMatrices();
    std::array<glm::mat4, 6> GetLightSpaceMatrices(float aspect = 1.0f);
    PointLightGPU ToGPUParameters();
};


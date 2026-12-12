#pragma once
#include "Attenuated.h"
#include "Directional.h"
#include "Positional.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

/*
* * * * FOR SHADERS * * * *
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
*/

struct SpotLightGPU
{
    glm::vec3 Ambient;   float Near;
    glm::vec3 Diffuse;   float Far;
    glm::vec3 Specular;  float CutOff;
    glm::vec3 Position;  float OuterCutOff;
    glm::vec3 Direction; float Kc;
    float Kl;
    float Kq;
    float Padding[2];
};
static_assert(sizeof(SpotLightGPU) == 96);


class SpotLight : public LightBase, public Attenuated, public Positional, public Directional
{
public:
	float CutOff{}, OuterCutOff{}; //in degrees
public:
	SpotLight() = default;
	SpotLight(glm::vec3 ambient, glm::vec3 diffuse, glm::vec3 specular, glm::vec3 position, glm::vec3 direction, float kc, float kl, float kq, float cutOff, float outerCutOff) : LightBase(ambient, diffuse, specular), Attenuated(kc, kl, kq), Positional(position), Directional(direction), CutOff(cutOff), OuterCutOff(outerCutOff) {};
    glm::mat4 GetProjectionMatrix();
    glm::mat4 GetViewMatrix();
    glm::mat4 GetLightSpaceMatrix();
    SpotLightGPU ToGPUParameters();
};


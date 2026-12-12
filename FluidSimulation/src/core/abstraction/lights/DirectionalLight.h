#pragma once
#include "LightBase.h"
#include "Directional.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

/*
* * * * FOR SHADERS * * * *
struct DirectionalLight
{
    vec3 Ambient;   float Near;
    vec3 Diffuse;   float Far;
    vec3 Specular;
    vec3 Direction;
};
*/

struct DirectionalLightGPU
{
    glm::vec3 Ambient;   float Near;
    glm::vec3 Diffuse;   float Far;
    glm::vec3 Specular;  float Padding0;
    glm::vec3 Direction; float Padding1;
};
static_assert(sizeof(DirectionalLightGPU) == 64);

class DirectionalLight : public LightBase, public Directional
{
public:
    DirectionalLight() = default;
	DirectionalLight(glm::vec3 ambient, glm::vec3 diffuse, glm::vec3 specular, glm::vec3 direction) : LightBase(ambient, diffuse, specular), Directional(direction) {};
    glm::mat4 GetProjectionMatrix(double left = -10.0, double right = 10.0, double bottom = -10.0, double top = 10.0);
    glm::mat4 GetViewMatrix(glm::vec3 center = glm::vec3(0, 0, 0), float distanceAway = 15);
    glm::mat4 GetLightSpaceMatrix();
    DirectionalLightGPU ToGPUParameters();
};


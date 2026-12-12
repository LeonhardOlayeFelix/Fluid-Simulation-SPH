#pragma once
#include "LightBase.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

class Attenuated
{
protected:
	Attenuated() = default;
	Attenuated(float kc, float kl, float kq) : Kc(kc), Kl(kl), Kq(kq) {};
	
public:
	float Kc{ 1.0f }, Kl{ 0.09f }, Kq{ 0.1f };
};


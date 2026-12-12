#pragma once
#include "LightBase.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

class Directional
{
protected:
	Directional() = default;
	Directional(glm::vec3 direction) : Direction(direction) {};
public: 
	glm::vec3 Direction;
};


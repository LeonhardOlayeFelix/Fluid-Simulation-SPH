#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>


class Positional
{
protected:
	Positional() = default;
	Positional(glm::vec3 position) : Position(position) {};
public:
	glm::vec3 Position{};

};


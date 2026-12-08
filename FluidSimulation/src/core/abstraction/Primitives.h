#pragma once

#include <vector>
#include <math.h>

struct Primitive {
	std::vector<float> positions;
	std::vector<unsigned int> indicies;
};

class Primitives
{
	static constexpr float PI = 3.14159265358979323846f;

public:

	Primitives() = delete;

	static Primitive Sphere(unsigned int sectorCount = 36, unsigned int stackCount = 18);
	static Primitive Circle(unsigned int n);
	static Primitive NDCQuad();

};


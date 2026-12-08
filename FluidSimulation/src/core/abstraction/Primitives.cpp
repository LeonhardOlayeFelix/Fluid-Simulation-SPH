#include "Primitives.h"

Primitive Primitives::Sphere(unsigned int sectorCount, unsigned int stackCount)
{
	std::vector<float> vertices;

	for (unsigned int i = 0; i <= stackCount; ++i)
	{
		float stackAngle = PI / 2 - i * (PI / stackCount); // +PI/2 (top) to -PI/2 (bottom)
		float xy = cosf(stackAngle);
		float z = sinf(stackAngle);

		for (unsigned int j = 0; j <= sectorCount; ++j)
		{
			float sectorAngle = j * (2 * PI / sectorCount);

			float x = xy * cosf(sectorAngle);
			float y = xy * sinf(sectorAngle);

			float u = (float)j / sectorCount;
			float v = (float)i / stackCount;

			vertices.insert(vertices.end(), {
				x, y, z,   // position
				x, y, z,   // normal (== position, unit sphere)
				u, v       // texcoord
				});
		}
	}


	std::vector<unsigned int> indices;

	for (unsigned int i = 0; i < stackCount; ++i)
	{
		unsigned int k1 = i * (sectorCount + 1);       // start of current stack
		unsigned int k2 = k1 + sectorCount + 1;        // start of next stack

		for (unsigned int j = 0; j < sectorCount; ++j, ++k1, ++k2)
		{
			// Skip degenerate triangles at the poles
			if (i != 0)
			{
				indices.insert(indices.end(), { k1, k2, k1 + 1 });
			}
			if (i != (stackCount - 1))
			{
				indices.insert(indices.end(), { k1 + 1, k2, k2 + 1 });
			}
		}
	}

	return { vertices, indices };
}

Primitive Primitives::Circle(unsigned int n)
{
	std::vector<float> vertices = { 0.0f, 0.0f, 0.0f };

	constexpr double PI = 3.141593;

	double factor = (2 * PI) / n;

	for (int k = 0; k < n; k++) {
		vertices.insert(vertices.end(), { (float)cos(factor * k), (float)sin(factor * k), 0 });
	}

	std::vector<unsigned int> indices = {};

	for (unsigned int i = 1; i < n; i++) {
		indices.insert(indices.end(), { 0, i, i + 1 });
	}

	indices.insert(indices.end(), { 0, n, 1 });

	return { vertices, indices };
}

Primitive Primitives::NDCQuad()
{

	std::vector<float> vertices = {
		-1.0f,  1.0f, 0.0f,   0.0f, 1.0f,
		-1.0f, -1.0f, 0.0f,   0.0f, 0.0f,
		 1.0f, -1.0f, 0.0f,   1.0f, 0.0f,
		 1.0f,  1.0f, 0.0f,   1.0f, 1.0f
	};

	std::vector<unsigned int> indices = {
	0, 1, 2,
	0, 2, 3 
	};

	return { vertices, indices };
}

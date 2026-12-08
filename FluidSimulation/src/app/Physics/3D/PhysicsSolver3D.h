#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <memory>
#include <functional>
#include <utility>

#include "../../Data/3D/ParticleData3D.h"
//#include "../../Data/3D/ParameterData3D.h"
#include "../../Data/3D/PhysicsData3D.h"

#include "../../../core/abstraction/includes.h"

class PhysicsSolver3D
{
public:
	PhysicsSolver3D(std::shared_ptr<PhysicsData3D> physicsState);

	void Update(double timeStep);
	void UpdateGPU(double timeStep);
};


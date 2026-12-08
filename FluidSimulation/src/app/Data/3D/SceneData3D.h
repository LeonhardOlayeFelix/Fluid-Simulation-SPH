#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <memory>
#include "PhysicsData3D.h"
#include "BoundingBox3D.h"
#include "../2D/BoundingBox2D.h"

struct SceneData3D {

	std::shared_ptr<PhysicsData3D> PhysicsData3D;

	BoundingBox2D Viewport;
	glm::vec2 ContentRegionAvailValue{};



	bool ImGuiViewportSizeChanged = true;

	unsigned int FramebufferTextureId{};


	SceneData3D();

};
#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <memory>
#include "PhysicsData3D.h"
#include "BoundingBox3D.h"
#include "BoundingBox2D.h"
#include "FluidParticleShaderTypes.h"

struct SceneData3D {

	std::shared_ptr<PhysicsData3D> PhysicsData3D;

	BoundingBox2D Viewport;
	glm::vec2 ContentRegionAvailValue{};

	bool ImGuiViewportSizeChanged = true;
	bool ParticleInspectorEnabled = false;
	bool ShowBoundaryParticles = false;
	bool ShowParticleDomain = true;

	int SpecimenIndex = 0;

	unsigned int FramebufferTextureId{};

	float VMax = 3.0f;
	float MaxDensityDeviation = 0.5f;

	FluidParticleShaderTypes FluidParticleShader = FluidParticleShaderTypes::VelocityShader;
	glm::vec3 PlainParticleColor{ 0.05, 0.20, 0.55 };
	glm::vec3 SurfaceParticleColor{ 1.00, 0.55, 0.20 };
	glm::vec3 SpecimenParticleColor{ 1.00, 0.55, 0.20 };
	glm::vec3 SpecimenNeighborColor{ 0.92 };
	bool HighlightSpecimenNeighbors = true;
	bool ShowKernelRadius = true;


	SceneData3D();

};
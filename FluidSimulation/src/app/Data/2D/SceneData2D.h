#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <memory>
#include "PhysicsData2D.h"
#include "BoundingBox2D.h"

enum class FluidParticleShaderTypes {
	PlainShader,
	SpecimenShader,
	VelocityShader,
	SurfaceTensionShader,
};


struct SceneData2D
{

	std::shared_ptr<PhysicsData2D> PhysicsData;

	BoundingBox2D Viewport;

	bool ShowForceArrow = false;
	bool ShowBoundaryParticles = false;
	bool ShowParticleDomain = true;
	bool ImGuiViewportSizeChanged = true;
	bool MatchBallSizeToSpacing = false;
	bool FlipForceArrow = false;
	bool InGridFormation;

	int ArrowLengthMax = 40;
	int ArrowWidth = 2;
	int SpecimenIndex = 0;

	unsigned int FramebufferTextureId{};
	unsigned int FramebufferTextureId2{};

	float VMax = 100;

	glm::vec2 ContentRegionAvailValue{};

	FluidParticleShaderTypes FluidParticleShader = FluidParticleShaderTypes::VelocityShader;
	glm::vec3 PlainParticleColor{ 0.05, 0.20, 0.55 };
	glm::vec3 SurfaceParticleColor{ 1.00, 0.55, 0.20 };
	glm::vec3 SpecimenParticleColor{ 1.00, 0.55, 0.20 };
	glm::vec3 SpecimenNeighborColor{ 0.92 };
	bool HighlightSpecimenNeighbors = true;
	bool ShowKernelRadius = true;


	SceneData2D();
};



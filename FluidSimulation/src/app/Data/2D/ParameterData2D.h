#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include "BoundingBox2D.h"

struct BoundaryParameters2D {
	BoundingBox2D ParticleDomain{glm::vec2(0, 0), glm::vec2(300, 300)};
	bool Stale = false;
};

struct FluidParameters2D {
	bool SimulationRunning = false;
	bool InfluencedByBoundaryParticles = true;
	bool InfluencedByGravity = true;
	bool InfluencedBySurfaceTension = true;
	bool InfluencedByPressure = true;
	bool InfluencedByViscousForce = true;

	bool ClampPressure = true;

	int FluidParticleCount = 50'000;

	float RestDensity = 6.0;
	float ParticleSpacing = 5.0;
	float SmoothingRadius{ 25 };
	float ParticleMass = RestDensity * ParticleSpacing * ParticleSpacing;
	float SurfaceTensionThreshold = 0.75 / SmoothingRadius;

	float Stiffness = 1'300'000.0f;
	float Viscosity = 10000;
	float Gamma1 = 0;
	float Gamma2 = 0;
	float TensionCoefficient = 4000000;
	float Gravity = 0;
	float TimeStep = 0;
};

struct FluidParameters2DGPU {
	int   InfluencedByBoundaryParticles;
	int   InfluencedByGravity;
	int   InfluencedBySurfaceTension;
	int   InfluencedByPressure;

	int   InfluencedByViscousForce;
	int   ClampPressure;
	int   FluidParticleCount;
	int	  BoundaryParticleCount;

	float RestDensity;
	float ParticleSpacing;
	float SmoothingRadius;
	float ParticleMass;

	float SurfaceTensionThreshold;
	float Stiffness;
	float Viscosity;
	float Gamma1;

	float Gamma2;
	float TensionCoefficient;
	float Gravity;
	float TimeStep;
};
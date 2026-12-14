#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include "BoundingBox3D.h"

// all quantities in SI units: metres, kilograms, seconds

struct BoundaryParameters3D {
	BoundingBox3D ParticleDomain{ glm::vec3(0, 0, 0), glm::vec3(1, 1, 1) };
	bool Stale = false;
};

struct FluidParameters3D {
	bool SimulationRunning = false;
	bool InfluencedByBoundaryParticles = true;
	bool InfluencedByGravity = true;
	bool InfluencedBySurfaceTension = true;
	bool InfluencedByPressure = true;
	bool InfluencedByViscousForce = true;

	bool ClampPressure = true;

	int FluidParticleCount = 30'000;

	float RestDensity = 1000.0f;                                                           
	float ParticleSpacing = 0.027f;                                                        
	float SmoothingRadius = 2.0f * ParticleSpacing;                                        
	float ParticleMass = RestDensity * ParticleSpacing * ParticleSpacing * ParticleSpacing;
	float SurfaceTensionThreshold = 0.75f / SmoothingRadius;                               

	float Stiffness = 250.0f;             
	float Viscosity = 2.7f;            
	float Gamma1 = 0;
	float Gamma2 = 0;
	float TensionCoefficient = 3.0f;   
	float Gravity = 0;
	float TimeStep = 0;
};

struct FluidParameters3DGPU {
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
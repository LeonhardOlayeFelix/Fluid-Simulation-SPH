#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <memory>
#include <vector>

#include "../Data/ParticleData3D.h"
#include "../Data/ParameterData3D.h"
#include "../Data/PhysicsData3D.h"

#include "../../core/abstraction/includes.h"

struct GammaTemplate3D {
	std::vector<glm::vec3> FluidPositions;
	std::vector<glm::vec3> BoundaryPositions;
};

class PhysicsSolver3D {

public:

	inline static float Gravity = -9.81f;
	inline static float CollisionDampingFactor = 0.6f;
	inline static float FluidParticleRadius = 0.01f;
	inline static float BoundaryParticleRadius = 0.01f;
	inline static constexpr float PI = 3.141592f;
	inline static constexpr unsigned int WorkGroupSize = 64;

private:
	ShaderStorageBuffer m_PositionsSSBO;
	ShaderStorageBuffer m_PredictedPositionsSSBO;
	ShaderStorageBuffer m_VelocitiesSSBO;
	ShaderStorageBuffer m_PredictedVelocitiesSSBO;
	ShaderStorageBuffer m_AccelerationsSSBO;
	ShaderStorageBuffer m_PressureForceDensitiesSSBO;
	ShaderStorageBuffer m_ViscousForceDensitiesSSBO;
	ShaderStorageBuffer m_SurfaceTensionForceDensitiesSSBO;
	ShaderStorageBuffer m_ColorFieldGradientsSSBO;
	ShaderStorageBuffer m_ResultantForceDensitiesSSBO;
	ShaderStorageBuffer m_DensitiesSSBO;
	ShaderStorageBuffer m_PressuresSSBO;
	ShaderStorageBuffer m_BoundaryPositionsSSBO;
	ShaderStorageBuffer m_StatisticsSSBO;

	ShaderStorageBuffer m_FluidCellCountsSSBO;
	ShaderStorageBuffer m_FluidCellKeysSSBO;
	ShaderStorageBuffer m_FluidCellSlotsSSBO;
	ShaderStorageBuffer m_FluidCellStartSSBO;
	ShaderStorageBuffer m_FluidCellBlockSumsSSBO;
	ShaderStorageBuffer m_FluidCellSortedSSBO;
	ShaderStorageBuffer m_BoundaryCellCountsSSBO;
	ShaderStorageBuffer m_BoundaryCellKeysSSBO;
	ShaderStorageBuffer m_BoundaryCellSlotsSSBO;
	ShaderStorageBuffer m_BoundaryCellStartSSBO;
	ShaderStorageBuffer m_BoundaryCellBlockSumsSSBO;
	ShaderStorageBuffer m_BoundaryCellSortedSSBO;



	ShaderProgram m_PredictedPropertiesComputeShader;
	ShaderProgram m_DensityAndPressureComputeShader;
	ShaderProgram m_PressureForceComputeShader;
	ShaderProgram m_ViscosityComputeShader;
	ShaderProgram m_SurfaceTensionComputeShader;
	ShaderProgram m_IntegrationComputeShader;

	ShaderProgram m_SpatialHashFluidCountsComputeShader;
	ShaderProgram m_SpatialHashFluidBlockScanComputeShader;
	ShaderProgram m_SpatialHashFluidBlockSumsScanComputeShader;
	ShaderProgram m_SpatialHashFluidOffsetsComputeShader;
	ShaderProgram m_SpatialHashFluidScatterComputeShader;

	ShaderProgram m_SpatialHashBoundaryCountsComputeShader;
	ShaderProgram m_SpatialHashBoundaryBlockScanComputeShader;
	ShaderProgram m_SpatialHashBoundaryBlockSumsScanComputeShader;
	ShaderProgram m_SpatialHashBoundaryOffsetsComputeShader;
	ShaderProgram m_SpatialHashBoundaryScatterComputeShader;

	UniformBuffer m_FluidParametersUBO;

public:
	PhysicsSolver3D(std::shared_ptr<PhysicsData3D> physicsState);

	void Update(double timeStep);
	void UpdateGPU(double timeStep);
	void BeginFrame(double timeStep);

private:
	std::shared_ptr<PhysicsData3D> m_PhysicsData;

	void InitialiseFluidGPUBuffers();
	void InitialiseBoundaryGPUBuffers();
	void InitialiseStatisticsGPUBuffers();
	void BindGPUBuffers();

	void updateGammaCorrectionCoefficients();
	void organiseFluidParticles();
	void organiseBoundaryParticles();

	GammaTemplate3D generateGammaCorrectionTemplate();
	void updateGamma1(const GammaTemplate3D& templ);
	void updateGamma2(const GammaTemplate3D& templ);
	static float poly6Kernel(float r2, float h2, float coeff);
	static glm::vec3 spikyKernelGradient(glm::vec3 r, float r2, float h, float h2, float coeff);

	inline FluidParameters3DGPU ToGPU(const FluidParameters3D& p)
	{
		FluidParameters3DGPU gpu{};

		gpu.InfluencedByBoundaryParticles = p.InfluencedByBoundaryParticles ? 1 : 0;
		gpu.InfluencedByGravity = p.InfluencedByGravity ? 1 : 0;
		gpu.InfluencedBySurfaceTension = p.InfluencedBySurfaceTension ? 1 : 0;
		gpu.InfluencedByPressure = p.InfluencedByPressure ? 1 : 0;

		gpu.InfluencedByViscousForce = p.InfluencedByViscousForce ? 1 : 0;
		gpu.ClampPressure = p.ClampPressure ? 1 : 0;
		gpu.FluidParticleCount = p.FluidParticleCount;
		gpu.BoundaryParticleCount = 0;

		gpu.RestDensity = p.RestDensity;
		gpu.ParticleSpacing = p.ParticleSpacing;
		gpu.SmoothingRadius = p.SmoothingRadius;
		gpu.ParticleMass = p.ParticleMass;

		gpu.SurfaceTensionThreshold = p.SurfaceTensionThreshold;
		gpu.Stiffness = p.Stiffness;
		gpu.Viscosity = p.Viscosity;
		gpu.Gamma1 = p.Gamma1;

		gpu.Gamma2 = p.Gamma2;
		gpu.TensionCoefficient = p.TensionCoefficient;
		gpu.Gravity = p.Gravity;
		gpu.TimeStep = p.TimeStep;

		return gpu;
	}

};
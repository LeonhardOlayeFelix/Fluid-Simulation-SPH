#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <memory>
#include <functional>
#include <utility>

#include "../../Data/2D/ParticleData2D.h"
#include "../../Data/2D/ParameterData2D.h"
#include "../../Data/2D/PhysicsData2D.h"

#include "../../../core/abstraction/includes.h"

struct GammaTemplate {
	std::vector<glm::vec2> FluidPositions;
	std::vector<glm::vec2> BoundaryPositions;

};

class PhysicsSolver2D {



public:

	inline static float MetersGravity = -9.81;
	inline static float PixelsPerMeter = 102;
	inline static float Gravity = MetersGravity * PixelsPerMeter * 2;
	inline static float CollisionDampingFactor = 0.6;
	inline static float FluidParticleRadius = 3;
	inline static float BoundaryParticleRadius = 3;
	inline static constexpr float PI = 3.141592;
	inline static unsigned int WorkGroupSize = 64;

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
	ShaderStorageBuffer m_FluidCellEntriesSSBO;
	ShaderStorageBuffer m_FluidCellStartsSSBO;
	ShaderStorageBuffer m_BoundaryCellEntriesSSBO;
	ShaderStorageBuffer m_BoundaryCellStartsSSBO;
	ShaderStorageBuffer m_BoundaryPositionsSSBO;
	ShaderStorageBuffer m_StatisticsSSBO;
	ShaderProgram m_PredictedPropertiesComputeShader;
	ShaderProgram m_SpatialHashFluidEntriesComputeShader;
	ShaderProgram m_SpatialHashFluidSortComputeShader;
	ShaderProgram m_SpatialHashFluidStartsComputeShader;
	ShaderProgram m_SpatialHashBoundaryEntriesComputeShader;
	ShaderProgram m_SpatialHashBoundarySortComputeShader;
	ShaderProgram m_SpatialHashBoundaryStartsComputeShader;
	ShaderProgram m_DensityAndPressureComputeShader;
	ShaderProgram m_PressureForceComputeShader;
	ShaderProgram m_ViscosityComputeShader;
	ShaderProgram m_SurfaceTensionComputeShader;
	ShaderProgram m_IntegrationComputeShader;

	UniformBuffer m_FluidParametersUBO;

public:
	PhysicsSolver2D(std::shared_ptr<PhysicsData2D> physicsState);

	void Update(double timeStep);
	void UpdateGPU(double timeStep);
	void UpdateCPU(double timeStep);

private:
	std::shared_ptr<PhysicsData2D> m_PhysicsData;
	std::vector<std::pair<uint32_t, uint32_t>> m_FluidCellEntries;      // (cell key, fluid index) pairs, sorted by key
	std::vector<uint32_t> m_FluidCellStarts;                            // by cell key: first entry in m_FluidCellEntries, or UINT32_MAX
	std::vector<std::pair<uint32_t, uint32_t>> m_BoundaryCellEntries;   // (cell key, boundary index) pairs, sorted by key
	std::vector<uint32_t> m_BoundaryCellStarts;                         // by cell key: first entry in m_BoundaryCellEntries, or UINT32_MAX

	std::vector<uint32_t> m_FluidNeighborIndices;                       // fluid neighbours of every fluid particle, one after another
	std::vector<uint32_t> m_BoundaryNeighborIndices;                    // boundary neighbours of every fluid particle, one after another
	std::vector<uint32_t> m_FluidNeighborOffsets;						// size N+1: particle i's range is [offsets[i], offsets[i+1])
	std::vector<uint32_t> m_BoundaryNeighborOffsets;                    // size N+1: particle i's range is [offsets[i], offsets[i+1])

	void InitialiseFluidGPUBuffers();
	void InitialiseBoundaryGPUBuffers();
	void InitialiseStatisticsGPUBuffers();
	void BindGPUBuffers();
	void WriteCPUIntoGPU();

	void UpdatePredictedProperties(double timeStep);
	void UpdateSpatialHashGrids();
	void UpdateParticleDensities();
	void UpdateParticlePressures();
	void UpdateParticlePressureForceDensities();
	void UpdateParticleViscosityForceDensities();
	void UpdateParticleSurfaceTensionForceDensities();
	void UpdateActualProperties(double timeStep);
	void DetectBoundaryCollision(size_t i);

	glm::vec2 getResultantPredictionForce();
	void updateBoundaryParticleSpatialHashGrid();
	void updateFluidParticleSpatialHashGrid();
	void updateFluidNeighborLists();
	void updateBoundaryNeighborLists();
	void updateGammaCorrectionCoefficients();
	uint32_t hashCell(int x, int y, uint32_t n);
	GammaTemplate generateGammaCorrectionTemplate();
	void updateGamma1(const GammaTemplate& templ);
	void updateGamma2(const GammaTemplate& templ);
	static float poly6Kernel(float r2, float h2, float coeff);
	static glm::vec2 poly6KernelGradient(glm::vec2 r, float r2, float h2, float coeff);
	static float poly6KernelLaplacian(float r2, float h2, float coeff);
	static glm::vec2 spikyKernelGradient(glm::vec2 r, float r2, float h, float h2, float coeff);
	static float viscosityLaplacianKernel2D(float r2, float h, float h2, float coeff);
	uint32_t getMaxForceNorm2();
	unsigned int getNextPowerOfTwo(size_t num);


	template <typename Callback>
	void ForEachFluidNeighbour(uint32_t particleIndex, Callback callback) {

		uint32_t offset = m_FluidNeighborOffsets[particleIndex];

		uint32_t numNeighbors = m_FluidNeighborOffsets[particleIndex + 1] - offset;

		for (uint32_t i = offset; i < offset + numNeighbors; i++) {

			uint32_t neighborIndex = m_FluidNeighborIndices[i];

			callback(neighborIndex);

		}
	}

	template <typename Callback>
	void ForEachBoundaryNeighbour(uint32_t particleIndex, Callback callback) {

		uint32_t offset = m_BoundaryNeighborOffsets[particleIndex];

		uint32_t numNeighbors = m_BoundaryNeighborOffsets[particleIndex + 1] - offset;

		for (uint32_t i = offset; i < offset + numNeighbors; i++) {

			uint32_t neighborIndex = m_BoundaryNeighborIndices[i];

			callback(neighborIndex);

		}
	}

	inline FluidParameters2DGPU ToGPU(const FluidParameters2D& p)
	{
		FluidParameters2DGPU gpu{};

		gpu.InfluencedByBoundaryParticles = p.InfluencedByBoundaryParticles ? 1 : 0;
		gpu.InfluencedByGravity = p.InfluencedByGravity ? 1 : 0;
		gpu.InfluencedBySurfaceTension = p.InfluencedBySurfaceTension ? 1 : 0;
		gpu.InfluencedByPressure = p.InfluencedByPressure ? 1 : 0;

		gpu.InfluencedByViscousForce = p.InfluencedByViscousForce ? 1 : 0;
		gpu.ClampPressure = p.ClampPressure ? 1 : 0;
		gpu.FluidParticleCount = p.FluidParticleCount;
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
		gpu.BoundaryParticleCount = 0.0f;

		return gpu;
	}

};


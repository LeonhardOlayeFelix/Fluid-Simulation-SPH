#include <cstdint>
#include <algorithm>
#include <utility>
#include <cmath>

#include "PhysicsSolver3D.h"
#include "../Data/ParticleData3D.h"
#include "../Data/PhysicsData3D.h"



PhysicsSolver3D::PhysicsSolver3D(std::shared_ptr<PhysicsData3D> physicsState) : m_PhysicsData(physicsState)
{
	m_PredictedPropertiesComputeShader = ShaderProgram("resources/shaders/3D/Compute/PredictedPropertiesComputeShader.shader");

	m_SpatialHashFluidEntriesComputeShader = ShaderProgram("resources/shaders/3D/Compute/SpatialHashFluidEntriesComputeShader.shader");
	m_SpatialHashFluidSortComputeShader = ShaderProgram("resources/shaders/3D/Compute/SpatialHashFluidSortComputeShader.shader");
	m_SpatialHashFluidStartsComputeShader = ShaderProgram("resources/shaders/3D/Compute/SpatialHashFluidStartsComputeShader.shader");

	m_SpatialHashFluidCountsComputeShader = ShaderProgram("resources/shaders/3D/Compute/SpatialHashFluidCountsComputeShader.shader");

	m_SpatialHashBoundaryEntriesComputeShader = ShaderProgram("resources/shaders/3D/Compute/SpatialHashBoundaryEntriesComputeShader.shader");
	m_SpatialHashBoundarySortComputeShader = ShaderProgram("resources/shaders/3D/Compute/SpatialHashBoundarySortComputeShader.shader");
	m_SpatialHashBoundaryStartsComputeShader = ShaderProgram("resources/shaders/3D/Compute/SpatialHashBoundaryStartsComputeShader.shader");

	m_DensityAndPressureComputeShader = ShaderProgram("resources/shaders/3D/Compute/DensityAndPressureComputeShader.shader");
	m_PressureForceComputeShader = ShaderProgram("resources/shaders/3D/Compute/PressureForceComputeShader.shader");
	m_ViscosityComputeShader = ShaderProgram("resources/shaders/3D/Compute/ViscosityComputeShader.shader");
	m_SurfaceTensionComputeShader = ShaderProgram("resources/shaders/3D/Compute/SurfaceTensionComputeShader.shader");
	m_IntegrationComputeShader = ShaderProgram("resources/shaders/3D/Compute/IntegrationComputeShader.shader");

	m_FluidParametersUBO = UniformBuffer(sizeof(FluidParameters3DGPU));
	m_FluidParametersUBO.BindToPoint(1);

	//set initial state
	organiseFluidParticles();
	organiseBoundaryParticles();
	updateGammaCorrectionCoefficients();

	InitialiseFluidGPUBuffers();
	InitialiseBoundaryGPUBuffers();
	InitialiseStatisticsGPUBuffers();
}

void PhysicsSolver3D::Update(double timeStep)
{
	if (m_PhysicsData->ReinitGPUBuffers)
	{
		InitialiseFluidGPUBuffers();
		m_PhysicsData->ReinitGPUBuffers = false;
	}

	if (m_PhysicsData->BoundaryParameters.Stale)
	{
		InitialiseBoundaryGPUBuffers();
		updateGammaCorrectionCoefficients();
	}

	bool running = m_PhysicsData->FluidParameters.SimulationRunning && m_PhysicsData->FluidData.size() > 0;

	if (running)
	{
		UpdateGPU(timeStep);
		m_PhysicsData->BoundaryParameters.Stale = false;
	}
}

void PhysicsSolver3D::UpdateGPU(double timeStep)
{
	uint32_t zero = 0;
	m_StatisticsSSBO.UpdateSubData(0, &zero, sizeof(uint32_t));

	// the boundary is static, so its grid only needs rebuilding when it changes
	bool rebuildBoundaryGrid = m_PhysicsData->BoundaryParameters.Stale;

	unsigned int fluidParticleCount = (unsigned int)m_PhysicsData->FluidData.size();
	unsigned int fluidGroupCount = (fluidParticleCount + WorkGroupSize - 1) / WorkGroupSize; //ceiling function using only integer arithmetic.
	unsigned int paddedFluidParticleCount = getNextPowerOfTwo(m_PhysicsData->FluidData.size());
	unsigned int paddedFluidGroupCount = (paddedFluidParticleCount + WorkGroupSize - 1) / WorkGroupSize;

	unsigned int boundaryParticleCount = (unsigned int)m_PhysicsData->BoundaryData.size();
	unsigned int boundaryGroupCount = (boundaryParticleCount + WorkGroupSize - 1) / WorkGroupSize; //ceiling function using only integer arithmetic.
	unsigned int paddedBoundaryParticleCount = getNextPowerOfTwo(m_PhysicsData->BoundaryData.size());
	unsigned int paddedBoundaryGroupCount = (paddedBoundaryParticleCount + WorkGroupSize - 1) / WorkGroupSize;

	BindGPUBuffers();

	FluidParameters3DGPU gpuParameters = ToGPU(m_PhysicsData->FluidParameters);
	gpuParameters.TimeStep = (float)timeStep;
	gpuParameters.FluidParticleCount = (int)fluidParticleCount;
	gpuParameters.BoundaryParticleCount = (int)boundaryParticleCount;
	gpuParameters.Gravity = m_PhysicsData->FluidParameters.InfluencedByGravity ? Gravity : 0.0f;

	m_FluidParametersUBO.SetData(&gpuParameters, sizeof(FluidParameters3DGPU), 0);
	m_FluidParametersUBO.BindToPoint(1);

	m_PredictedPropertiesComputeShader.DispatchCompute(fluidGroupCount, 1, 1);

	glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);

	//counts
	m_FluidCellCountsSSBO.ClearData(nullptr);
	m_FluidCellKeysSSBO.ClearData(nullptr);
	m_FluidCellSlotsSSBO.ClearData(nullptr);
	m_SpatialHashFluidCountsComputeShader.DispatchCompute(fluidGroupCount, 1, 1);

	glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);

	// entries
	m_SpatialHashFluidEntriesComputeShader.SetUniform1i("u_PaddedCount", paddedFluidParticleCount);
	m_SpatialHashFluidEntriesComputeShader.DispatchCompute(paddedFluidGroupCount, 1, 1);

	if (rebuildBoundaryGrid)
	{
		m_SpatialHashBoundaryEntriesComputeShader.SetUniform1i("u_PaddedCount", paddedBoundaryParticleCount);
		m_SpatialHashBoundaryEntriesComputeShader.DispatchCompute(paddedBoundaryGroupCount, 1, 1);
	}

	glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);

	// sort
	m_SpatialHashFluidSortComputeShader.SetUniform1i("u_PaddedCount", paddedFluidParticleCount);

	for (unsigned int k = 2; k <= paddedFluidParticleCount; k <<= 1)
	{
		for (unsigned int j = k >> 1; j > 0; j >>= 1) {

			m_SpatialHashFluidSortComputeShader.SetUniform1i("u_K", k);
			m_SpatialHashFluidSortComputeShader.SetUniform1i("u_J", j);
			m_SpatialHashFluidSortComputeShader.DispatchCompute(paddedFluidGroupCount, 1, 1);

			glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);
		}
	}

	if (rebuildBoundaryGrid)
	{
		m_SpatialHashBoundarySortComputeShader.SetUniform1i("u_PaddedCount", paddedBoundaryParticleCount);

		for (unsigned int k = 2; k <= paddedBoundaryParticleCount; k <<= 1)
		{
			for (unsigned int j = k >> 1; j > 0; j >>= 1) {

				m_SpatialHashBoundarySortComputeShader.SetUniform1i("u_K", k);
				m_SpatialHashBoundarySortComputeShader.SetUniform1i("u_J", j);
				m_SpatialHashBoundarySortComputeShader.DispatchCompute(paddedBoundaryGroupCount, 1, 1);

				glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);
			}
		}
	}

	// starts
	uint32_t empty = 0xFFFFFFFF;
	m_FluidCellStartsSSBO.ClearData(&empty);
	m_SpatialHashFluidStartsComputeShader.DispatchCompute(fluidGroupCount, 1, 1);

	if (rebuildBoundaryGrid)
	{
		m_BoundaryCellStartsSSBO.ClearData(&empty);
		m_SpatialHashBoundaryStartsComputeShader.DispatchCompute(boundaryGroupCount, 1, 1);
	}

	glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);

	m_DensityAndPressureComputeShader.DispatchCompute(fluidGroupCount, 1, 1);

	glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);

	m_PressureForceComputeShader.DispatchCompute(fluidGroupCount, 1, 1);
	m_ViscosityComputeShader.DispatchCompute(fluidGroupCount, 1, 1);
	m_SurfaceTensionComputeShader.DispatchCompute(fluidGroupCount, 1, 1);

	glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);

	const BoundingBox3D& bounds = m_PhysicsData->BoundaryParameters.ParticleDomain;

	m_IntegrationComputeShader.SetUniform3f("u_DomainMin", bounds.min());
	m_IntegrationComputeShader.SetUniform3f("u_DomainMax", bounds.max());
	m_IntegrationComputeShader.SetUniform1f("u_CollisionDampingFactor", CollisionDampingFactor);

	m_IntegrationComputeShader.DispatchCompute(fluidGroupCount, 1, 1);

	glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);
}

void PhysicsSolver3D::InitialiseFluidGPUBuffers()
{
	FluidData3D& fluidData = m_PhysicsData->FluidData;

	size_t count = fluidData.size();
	size_t vectorBytes = count * sizeof(glm::vec4);
	size_t scalarBytes = count * sizeof(float);
	size_t uintBytes = count * sizeof(uint32_t);

	m_PositionsSSBO = ShaderStorageBuffer(fluidData.Positions);
	m_PredictedPositionsSSBO = ShaderStorageBuffer::CreateEmpty(vectorBytes);
	m_VelocitiesSSBO = ShaderStorageBuffer::CreateEmpty(vectorBytes);
	m_PredictedVelocitiesSSBO = ShaderStorageBuffer::CreateEmpty(vectorBytes);
	m_AccelerationsSSBO = ShaderStorageBuffer::CreateEmpty(vectorBytes);
	m_PressureForceDensitiesSSBO = ShaderStorageBuffer::CreateEmpty(vectorBytes);
	m_ViscousForceDensitiesSSBO = ShaderStorageBuffer::CreateEmpty(vectorBytes);
	m_SurfaceTensionForceDensitiesSSBO = ShaderStorageBuffer::CreateEmpty(vectorBytes);
	m_ColorFieldGradientsSSBO = ShaderStorageBuffer::CreateEmpty(vectorBytes);
	m_ResultantForceDensitiesSSBO = ShaderStorageBuffer::CreateEmpty(vectorBytes);
	m_DensitiesSSBO = ShaderStorageBuffer::CreateEmpty(scalarBytes);
	m_PressuresSSBO = ShaderStorageBuffer::CreateEmpty(scalarBytes);
	m_FluidCellEntriesSSBO = ShaderStorageBuffer::CreateEmpty(getNextPowerOfTwo(count) * 2 * sizeof(uint32_t));
	m_FluidCellStartsSSBO = ShaderStorageBuffer::CreateEmpty(uintBytes);
	m_FluidCellCountsSSBO = ShaderStorageBuffer::CreateEmpty(uintBytes);
	m_FluidCellKeysSSBO = ShaderStorageBuffer::CreateEmpty(uintBytes);
	m_FluidCellSlotsSSBO = ShaderStorageBuffer::CreateEmpty(uintBytes);

	m_VelocitiesSSBO.ClearData(nullptr);
	m_PredictedVelocitiesSSBO.ClearData(nullptr);
	m_AccelerationsSSBO.ClearData(nullptr);
	m_ColorFieldGradientsSSBO.ClearData(nullptr);
	m_ResultantForceDensitiesSSBO.ClearData(nullptr);

	GPUSSBOIDs& ids = m_PhysicsData->GPUSSBOIds;

	ids.PositionsID = m_PositionsSSBO.GetId();
	ids.PredictedPositionsID = m_PredictedPositionsSSBO.GetId();
	ids.VelocitiesID = m_VelocitiesSSBO.GetId();
	ids.PredictedVelocitiesID = m_PredictedVelocitiesSSBO.GetId();
	ids.AccelerationsID = m_AccelerationsSSBO.GetId();
	ids.PressureForceDensitiesID = m_PressureForceDensitiesSSBO.GetId();
	ids.ViscousForceDensitiesID = m_ViscousForceDensitiesSSBO.GetId();
	ids.SurfaceTensionForceDensitiesID = m_SurfaceTensionForceDensitiesSSBO.GetId();
	ids.ColorFieldGradientsID = m_ColorFieldGradientsSSBO.GetId();
	ids.ResultantForceDensitiesID = m_ResultantForceDensitiesSSBO.GetId();
	ids.DensitiesID = m_DensitiesSSBO.GetId();
	ids.PressuresID = m_PressuresSSBO.GetId();
	ids.FluidCellEntriesID = m_FluidCellEntriesSSBO.GetId();
	ids.FluidCellStartsID = m_FluidCellStartsSSBO.GetId();
	ids.FluidCellCountsID = m_FluidCellCountsSSBO.GetId();
	ids.FluidCellKeysID = m_FluidCellKeysSSBO.GetId();
	ids.FluidCellSlotsID = m_FluidCellSlotsSSBO.GetId();
}

void PhysicsSolver3D::InitialiseBoundaryGPUBuffers()
{
	BoundaryData3D& boundaryData = m_PhysicsData->BoundaryData;

	m_BoundaryPositionsSSBO = ShaderStorageBuffer(boundaryData.Positions);
	m_BoundaryCellEntriesSSBO = ShaderStorageBuffer::CreateEmpty(getNextPowerOfTwo(boundaryData.size()) * 2 * sizeof(uint32_t));
	m_BoundaryCellStartsSSBO = ShaderStorageBuffer::CreateEmpty(boundaryData.size() * sizeof(uint32_t));

	GPUSSBOIDs& ids = m_PhysicsData->GPUSSBOIds;

	ids.BoundaryPositionsID = m_BoundaryPositionsSSBO.GetId();
	ids.BoundaryCellEntriesID = m_BoundaryCellEntriesSSBO.GetId();
	ids.BoundaryCellStartsID = m_BoundaryCellStartsSSBO.GetId();
}

void PhysicsSolver3D::InitialiseStatisticsGPUBuffers()
{
	m_StatisticsSSBO = ShaderStorageBuffer::CreateEmpty(sizeof(uint32_t));

	m_PhysicsData->GPUSSBOIds.StatisticsID = m_StatisticsSSBO.GetId();
}

void PhysicsSolver3D::BindGPUBuffers()
{
	m_PositionsSSBO.BindBase(SSBOBinding::Positions);
	m_PredictedPositionsSSBO.BindBase(SSBOBinding::PredictedPositions);
	m_VelocitiesSSBO.BindBase(SSBOBinding::Velocities);
	m_PredictedVelocitiesSSBO.BindBase(SSBOBinding::PredictedVelocities);
	m_AccelerationsSSBO.BindBase(SSBOBinding::Accelerations);
	m_PressureForceDensitiesSSBO.BindBase(SSBOBinding::PressureForceDensities);
	m_ViscousForceDensitiesSSBO.BindBase(SSBOBinding::ViscousForceDensities);
	m_SurfaceTensionForceDensitiesSSBO.BindBase(SSBOBinding::SurfaceTensionForceDensities);
	m_ColorFieldGradientsSSBO.BindBase(SSBOBinding::ColorFieldGradients);
	m_ResultantForceDensitiesSSBO.BindBase(SSBOBinding::ResultantForceDensities);
	m_DensitiesSSBO.BindBase(SSBOBinding::Densities);
	m_PressuresSSBO.BindBase(SSBOBinding::Pressures);
	m_BoundaryPositionsSSBO.BindBase(SSBOBinding::BoundaryPositions);
	m_StatisticsSSBO.BindBase(SSBOBinding::Statistics);
	m_FluidCellEntriesSSBO.BindBase(SSBOBinding::FluidCellEntries);
	m_FluidCellStartsSSBO.BindBase(SSBOBinding::FluidCellStarts);
	m_BoundaryCellEntriesSSBO.BindBase(SSBOBinding::BoundaryCellEntries);
	m_BoundaryCellStartsSSBO.BindBase(SSBOBinding::BoundaryCellStarts);
	
	m_FluidCellCountsSSBO.BindBase(SSBOBinding::FluidCellCounts);
	m_FluidCellKeysSSBO.BindBase(SSBOBinding::FluidCellKeys);
	m_FluidCellSlotsSSBO.BindBase(SSBOBinding::FluidCellSlots);
}

void PhysicsSolver3D::updateGammaCorrectionCoefficients()
{
	GammaTemplate3D templ = generateGammaCorrectionTemplate();

	updateGamma1(templ);
	updateGamma2(templ);
}

void PhysicsSolver3D::organiseFluidParticles()
{
	m_PhysicsData->OrganiseFluidParticles(m_PhysicsData->FluidParameters.FluidParticleCount, m_PhysicsData->FluidParameters.ParticleSpacing);
}

void PhysicsSolver3D::organiseBoundaryParticles()
{
	m_PhysicsData->OrganiseBoundaryParticles();
}

GammaTemplate3D PhysicsSolver3D::generateGammaCorrectionTemplate()
{
	//boundary: a square plane at y = 0. fluid: a cuboid of layers above it.
	//the test particle is FluidPositions[0], one spacing above the centre of the plane.

	GammaTemplate3D templ;

	const FluidParameters3D& fluidParameters = m_PhysicsData->FluidParameters;
	float d = fluidParameters.ParticleSpacing;

	int K = std::ceil(fluidParameters.SmoothingRadius / fluidParameters.ParticleSpacing) + 1;

	//boundary plane
	for (int x = -K; x <= K; x++) {
		for (int z = -K; z <= K; z++) {
			templ.BoundaryPositions.push_back({ x * d, 0, z * d });
		}
	}

	//test particle first
	templ.FluidPositions.push_back({ 0, d, 0 });

	for (int layer = 1; layer <= K + 1; layer++) {
		for (int x = -K; x <= K; x++) {
			for (int z = -K; z <= K; z++) {

				if (layer == 1 && x == 0 && z == 0) continue;

				templ.FluidPositions.push_back({ x * d, layer * d, z * d });
			}
		}
	}

	return templ;
}

void PhysicsSolver3D::updateGamma1(const GammaTemplate3D& templ)
{
	FluidParameters3D& fluidParameters = m_PhysicsData->FluidParameters;

	float d = fluidParameters.ParticleSpacing;
	float h = fluidParameters.SmoothingRadius;
	float h2 = h * h;
	float h9 = h2 * h2 * h2 * h2 * h;
	float coeff = 315.0f / (64.0f * PI * h9);

	float c1 = 1 / (d * d * d);

	float c2 = 0;

	for (int i = 0; i < templ.FluidPositions.size(); i++) {

		glm::vec3 r = templ.FluidPositions[0] - templ.FluidPositions[i];
		float r2 = glm::dot(r, r);

		c2 += poly6Kernel(r2, h2, coeff);
	}

	float c3 = 0;

	for (int i = 0; i < templ.BoundaryPositions.size(); i++) {

		glm::vec3 r = templ.FluidPositions[0] - templ.BoundaryPositions[i];
		float r2 = glm::dot(r, r);

		c3 += poly6Kernel(r2, h2, coeff);
	}

	fluidParameters.Gamma1 = (c1 - c2) / c3;
}

void PhysicsSolver3D::updateGamma2(const GammaTemplate3D& templ)
{
	FluidParameters3D& fluidParameters = m_PhysicsData->FluidParameters;

	float h = fluidParameters.SmoothingRadius;
	float h2 = h * h;
	float h6 = h2 * h2 * h2;
	float coeff = -45.0f / (PI * h6);

	glm::vec3 c1{};

	for (int i = 0; i < templ.FluidPositions.size(); i++) {

		glm::vec3 r = templ.FluidPositions[0] - templ.FluidPositions[i];
		float r2 = glm::dot(r, r);

		c1 += spikyKernelGradient(r, r2, h, h2, coeff);
	}

	glm::vec3 c2{};

	for (int i = 0; i < templ.BoundaryPositions.size(); i++) {

		glm::vec3 r = templ.FluidPositions[0] - templ.BoundaryPositions[i];
		float r2 = glm::dot(r, r);

		c2 += spikyKernelGradient(r, r2, h, h2, coeff);
	}

	float numerator = glm::dot(c1, c2);
	float denominator = glm::dot(c2, c2);

	fluidParameters.Gamma2 = -numerator / denominator;
}

float PhysicsSolver3D::poly6Kernel(float r2, float h2, float coeff)
{
	if (r2 >= h2) return 0.0f;

	float diff = h2 - r2;

	return coeff * diff * diff * diff;
}

glm::vec3 PhysicsSolver3D::spikyKernelGradient(glm::vec3 r, float r2, float h, float h2, float coeff)
{
	if (r2 == 0.0f || r2 >= h2) return glm::vec3(0);

	float dst = std::sqrt(r2);

	float diff = h - dst;

	return coeff * diff * diff * (r / dst);
}

unsigned int PhysicsSolver3D::getNextPowerOfTwo(size_t num)
{
	size_t paddedCount = 1;
	while (paddedCount < num)
		paddedCount *= 2;

	return paddedCount;
}
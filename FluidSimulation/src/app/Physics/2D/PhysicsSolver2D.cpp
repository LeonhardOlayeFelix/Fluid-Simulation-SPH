#include <cstdint>
#include <algorithm>
#include <utility>
#include <bit>

#include "PhysicsSolver2D.h"
#include "../../Data/2D/ParticleData2D.h"
#include "../../Data/2D/PhysicsData2D.h"



PhysicsSolver2D::PhysicsSolver2D(std::shared_ptr<PhysicsData2D> physicsState) : m_PhysicsData(physicsState)
{
	m_PredictedPropertiesComputeShader = ShaderProgram("resources/shaders/2D/PredictedPropertiesComputeShader.shader");

	m_SpatialHashFluidEntriesComputeShader = ShaderProgram("resources/shaders/2D/SpatialHashFluidEntriesComputeShader.shader");
	m_SpatialHashFluidSortComputeShader = ShaderProgram("resources/shaders/2D/SpatialHashFluidSortComputeShader.shader");
	m_SpatialHashFluidStartsComputeShader = ShaderProgram("resources/shaders/2D/SpatialHashFluidStartsComputeShader.shader");

	m_SpatialHashBoundaryEntriesComputeShader = ShaderProgram("resources/shaders/2D/SpatialHashBoundaryEntriesComputeShader.shader");
	m_SpatialHashBoundarySortComputeShader = ShaderProgram("resources/shaders/2D/SpatialHashBoundarySortComputeShader.shader");
	m_SpatialHashBoundaryStartsComputeShader = ShaderProgram("resources/shaders/2D/SpatialHashBoundaryStartsComputeShader.shader");


	m_DensityAndPressureComputeShader = ShaderProgram("resources/shaders/2D/DensityAndPressureComputeShader.shader");
	m_PressureForceComputeShader = ShaderProgram("resources/shaders/2D/PressureForceComputeShader.shader");
	m_ViscosityComputeShader = ShaderProgram("resources/shaders/2D/ViscosityComputeShader.shader");
	m_SurfaceTensionComputeShader = ShaderProgram("resources/shaders/2D/SurfaceTensionComputeShader.shader");
	m_IntegrationComputeShader = ShaderProgram("resources/shaders/2D/IntegrationComputeShader.shader");


	m_FluidParametersUBO = UniformBuffer(sizeof(FluidParameters2DGPU));
	m_FluidParametersUBO.BindToPoint(1);
	InitialiseFluidGPUBuffers();
	InitialiseBoundaryGPUBuffers();
	InitialiseStatisticsGPUBuffers();
}

void PhysicsSolver2D::Update(double timeStep)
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
		updateBoundaryParticleSpatialHashGrid();
	}

	bool running = m_PhysicsData->FluidParameters.SimulationRunning && m_PhysicsData->FluidData.size() > 0;

	if (running)
	{
		if (m_PhysicsData->UseComputeShader)
			UpdateGPU(timeStep);
		else
			UpdateCPU(timeStep);

		m_PhysicsData->BoundaryParameters.Stale = false;
	}

	if (!m_PhysicsData->UseComputeShader)
		WriteCPUIntoGPU();
}

void PhysicsSolver2D::UpdateGPU(double timeStep)
{
	uint32_t zero = 0;
	m_StatisticsSSBO.UpdateSubData(0, &zero, sizeof(uint32_t));

	unsigned int fluidParticleCount = (unsigned int)m_PhysicsData->FluidData.size();
	unsigned int fluidGroupCount = (fluidParticleCount + WorkGroupSize - 1) / WorkGroupSize; //ceiling function using only integer arithmetic.
	unsigned int paddedFluidParticleCount = getNextPowerOfTwo(m_PhysicsData->FluidData.size());
	unsigned int paddedFluidGroupCount = (paddedFluidParticleCount + WorkGroupSize - 1) / WorkGroupSize;

	unsigned int boundaryParticleCount = (unsigned int)m_PhysicsData->BoundaryData.size();
	unsigned int boundaryGroupCount = (boundaryParticleCount + WorkGroupSize - 1) / WorkGroupSize; //ceiling function using only integer arithmetic.
	unsigned int paddedBoundaryParticleCount = getNextPowerOfTwo(m_PhysicsData->BoundaryData.size());
	unsigned int paddedBoundaryGroupCount = (paddedBoundaryParticleCount + WorkGroupSize - 1) / WorkGroupSize;

	BindGPUBuffers();

	FluidParameters2DGPU gpuParameters = ToGPU(m_PhysicsData->FluidParameters);
	gpuParameters.TimeStep = (float)timeStep;
	gpuParameters.FluidParticleCount = (int)fluidParticleCount;
	gpuParameters.BoundaryParticleCount = m_PhysicsData->BoundaryData.size();
	gpuParameters.Gravity = m_PhysicsData->FluidParameters.InfluencedByGravity ? Gravity : 0.0f;

	m_FluidParametersUBO.SetData(&gpuParameters, sizeof(FluidParameters2DGPU), 0);
	m_FluidParametersUBO.BindToPoint(1);

	m_PredictedPropertiesComputeShader.DispatchCompute(fluidGroupCount, 1, 1);

	glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);

	m_SpatialHashFluidEntriesComputeShader.SetUniform1i("u_PaddedCount", paddedFluidParticleCount);
	m_SpatialHashFluidEntriesComputeShader.DispatchCompute(paddedFluidGroupCount, 1, 1);
	m_SpatialHashBoundaryEntriesComputeShader.SetUniform1i("u_PaddedCount", paddedBoundaryParticleCount);
	m_SpatialHashBoundaryEntriesComputeShader.DispatchCompute(paddedBoundaryGroupCount, 1, 1);

	glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);

	m_SpatialHashFluidSortComputeShader.SetUniform1i("u_PaddedCount", paddedFluidParticleCount);
	m_SpatialHashBoundarySortComputeShader.SetUniform1i("u_PaddedCount", paddedBoundaryParticleCount);

	for (unsigned int k = 2; k <= paddedFluidParticleCount; k <<= 1)
	{
		for (unsigned int j = k >> 1; j > 0; j >>= 1) {

			m_SpatialHashFluidSortComputeShader.SetUniform1i("u_K", k);
			m_SpatialHashFluidSortComputeShader.SetUniform1i("u_J", j);
			m_SpatialHashFluidSortComputeShader.DispatchCompute(paddedFluidGroupCount, 1, 1);

			glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);
		}
	}

	for (unsigned int k = 2; k <= paddedBoundaryParticleCount; k <<= 1)
	{
		for (unsigned int j = k >> 1; j > 0; j >>= 1) {

			m_SpatialHashBoundarySortComputeShader.SetUniform1i("u_K", k);
			m_SpatialHashBoundarySortComputeShader.SetUniform1i("u_J", j);
			m_SpatialHashBoundarySortComputeShader.DispatchCompute(paddedBoundaryGroupCount, 1, 1);

			glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);
		}
	}

	uint32_t empty = 0xFFFFFFFF;
	m_FluidCellStartsSSBO.ClearData(&empty);
	m_BoundaryCellStartsSSBO.ClearData(&empty);
	m_SpatialHashFluidStartsComputeShader.DispatchCompute(fluidGroupCount, 1, 1);
	m_SpatialHashBoundaryStartsComputeShader.DispatchCompute(boundaryGroupCount, 1, 1);

	glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);

	m_DensityAndPressureComputeShader.DispatchCompute(fluidGroupCount, 1, 1);

	glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);

	m_PressureForceComputeShader.DispatchCompute(fluidGroupCount, 1, 1);
	m_ViscosityComputeShader.DispatchCompute(fluidGroupCount, 1, 1);
	m_SurfaceTensionComputeShader.DispatchCompute(fluidGroupCount, 1, 1);

	glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);

	const BoundingBox2D& bounds = m_PhysicsData->BoundaryParameters.ParticleDomain;

	m_IntegrationComputeShader.SetUniform2f("u_DomainMin", bounds.min());
	m_IntegrationComputeShader.SetUniform2f("u_DomainMax", bounds.max());
	m_IntegrationComputeShader.SetUniform1f("u_FluidParticleRadius", FluidParticleRadius);
	m_IntegrationComputeShader.SetUniform1f("u_CollisionDampingFactor", CollisionDampingFactor);

	m_IntegrationComputeShader.DispatchCompute(fluidGroupCount, 1, 1);

	glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);

}

void PhysicsSolver2D::UpdateCPU(double timeStep)
{
	UpdatePredictedProperties(timeStep);

	UpdateSpatialHashGrids();

	UpdateParticleDensities();

	UpdateParticlePressures();

	UpdateParticlePressureForceDensities();

	UpdateParticleViscosityForceDensities();

	UpdateParticleSurfaceTensionForceDensities();

	UpdateActualProperties(timeStep);
}

void PhysicsSolver2D::InitialiseFluidGPUBuffers()
{
	FluidData2D& fluidData = m_PhysicsData->FluidData;

	m_PositionsSSBO =						ShaderStorageBuffer(fluidData.Positions);
	m_PredictedPositionsSSBO =				ShaderStorageBuffer(fluidData.PredictedPositions);
	m_VelocitiesSSBO =						ShaderStorageBuffer(fluidData.Velocities);
	m_PredictedVelocitiesSSBO =				ShaderStorageBuffer(fluidData.PredictedVelocities);
	m_AccelerationsSSBO =					ShaderStorageBuffer(fluidData.Accelerations);
	m_PressureForceDensitiesSSBO =			ShaderStorageBuffer(fluidData.PressureForceDensities);
	m_ViscousForceDensitiesSSBO =			ShaderStorageBuffer(fluidData.ViscousForceDensities);
	m_SurfaceTensionForceDensitiesSSBO =	ShaderStorageBuffer(fluidData.SurfaceTensionForceDensities);
	m_ColorFieldGradientsSSBO =				ShaderStorageBuffer(fluidData.ColorFieldGradients);
	m_ResultantForceDensitiesSSBO =			ShaderStorageBuffer(fluidData.ResultantForceDensities);
	m_DensitiesSSBO =						ShaderStorageBuffer(fluidData.Densities);
	m_PressuresSSBO =						ShaderStorageBuffer(fluidData.Pressures);
	m_FluidCellEntriesSSBO =				ShaderStorageBuffer::CreateEmpty(getNextPowerOfTwo(m_PhysicsData->FluidData.size()) * 2 * sizeof(uint32_t));
	m_FluidCellStartsSSBO =					ShaderStorageBuffer::CreateEmpty(fluidData.size() * sizeof(uint32_t));
	
	GPUSSBOIDs& ids = m_PhysicsData->GPUSSBOIds;

	ids.PositionsID =						m_PositionsSSBO.GetId();
	ids.PredictedPositionsID =				m_PredictedPositionsSSBO.GetId();
	ids.VelocitiesID =						m_VelocitiesSSBO.GetId();
	ids.PredictedVelocitiesID =				m_PredictedVelocitiesSSBO.GetId();
	ids.AccelerationsID =					m_AccelerationsSSBO.GetId();
	ids.PressureForceDensitiesID =			m_PressureForceDensitiesSSBO.GetId();
	ids.ViscousForceDensitiesID =			m_ViscousForceDensitiesSSBO.GetId();
	ids.SurfaceTensionForceDensitiesID =	m_SurfaceTensionForceDensitiesSSBO.GetId();
	ids.ColorFieldGradientsID =				m_ColorFieldGradientsSSBO.GetId();
	ids.ResultantForceDensitiesID =			m_ResultantForceDensitiesSSBO.GetId();
	ids.DensitiesID =					 	m_DensitiesSSBO.GetId();
	ids.PressuresID =						m_PressuresSSBO.GetId();
	ids.FluidCellEntriesID =				m_FluidCellEntriesSSBO.GetId();
	ids.FluidCellStartsID =					m_FluidCellStartsSSBO.GetId();
}

void PhysicsSolver2D::InitialiseBoundaryGPUBuffers()
{
	BoundaryData2D& boundaryData = m_PhysicsData->BoundaryData;

	m_BoundaryPositionsSSBO = ShaderStorageBuffer(m_PhysicsData->BoundaryData.Positions);
	m_BoundaryCellEntriesSSBO = ShaderStorageBuffer::CreateEmpty(getNextPowerOfTwo(m_PhysicsData->BoundaryData.size()) * 2 * sizeof(uint32_t));
	m_BoundaryCellStartsSSBO = ShaderStorageBuffer::CreateEmpty(boundaryData.size() * sizeof(uint32_t));

	GPUSSBOIDs& ids = m_PhysicsData->GPUSSBOIds;


	ids.BoundaryPositionsID = m_BoundaryPositionsSSBO.GetId();
	ids.BoundaryCellEntriesID = m_BoundaryCellEntriesSSBO.GetId();
	ids.BoundaryCellStartsID = m_BoundaryCellStartsSSBO.GetId();
}

void PhysicsSolver2D::InitialiseStatisticsGPUBuffers()
{
	m_StatisticsSSBO = ShaderStorageBuffer::CreateEmpty(sizeof(uint32_t));

	m_PhysicsData->GPUSSBOIds.StatisticsID = m_StatisticsSSBO.GetId();
}

void PhysicsSolver2D::BindGPUBuffers()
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
}

void PhysicsSolver2D::WriteCPUIntoGPU()
{
	const FluidData2D& fluidData = m_PhysicsData->FluidData;

	m_PositionsSSBO.UpdateData(fluidData.Positions.data(), fluidData.Positions.size() * sizeof(glm::vec2));
	m_VelocitiesSSBO.UpdateData(fluidData.Velocities.data(), fluidData.Velocities.size() * sizeof(glm::vec2));
	m_ColorFieldGradientsSSBO.UpdateData(fluidData.ColorFieldGradients.data(), fluidData.ColorFieldGradients.size() * sizeof(glm::vec2));
	m_ResultantForceDensitiesSSBO.UpdateData(fluidData.ResultantForceDensities.data(), fluidData.ResultantForceDensities.size() * sizeof(glm::vec2));
	m_BoundaryPositionsSSBO.UpdateData(m_PhysicsData->BoundaryData.Positions.data(), m_PhysicsData->BoundaryData.Positions.size() * sizeof(glm::vec2));

	uint32_t maxForceNorm2 = getMaxForceNorm2();
	m_StatisticsSSBO.UpdateSubData(0, &maxForceNorm2, sizeof(uint32_t));

	//need to write the spatial hashes into the buffers.
}

void PhysicsSolver2D::UpdatePredictedProperties(double timeStep)
{
	FluidData2D& fluidData = m_PhysicsData->FluidData;

	float dt = (float)timeStep;

	for (int i = 0; i < fluidData.size(); i++) {
		fluidData.PredictedVelocities[i] = fluidData.Velocities[i] + dt * getResultantPredictionForce();
		fluidData.PredictedPositions[i] = fluidData.Positions[i] + dt * fluidData.PredictedVelocities[i];
	}
}

void PhysicsSolver2D::UpdateSpatialHashGrids()
{
	if (m_PhysicsData->BoundaryParameters.Stale)
	{
		updateBoundaryParticleSpatialHashGrid();
	}

	updateFluidParticleSpatialHashGrid();
	updateFluidNeighborLists();
	updateBoundaryNeighborLists();
}

void PhysicsSolver2D::UpdateParticleDensities()
{
	FluidData2D& fluidData = m_PhysicsData->FluidData;
	BoundaryData2D& boundaryData = m_PhysicsData->BoundaryData;
	FluidParameters2D& fluidParameters = m_PhysicsData->FluidParameters;

	float h = fluidParameters.SmoothingRadius;
	float h2 = h * h;
	float h8 = h2 * h2 * h2 * h2;
	float coeff = 4.0f / (PI * h8);
	float particleMass = fluidParameters.ParticleMass;

	for (int i = 0; i < fluidData.size(); i++) {

		float fluidTerm = 0;

		ForEachFluidNeighbour(i, [&](int j) {

				glm::vec2 d = fluidData.PredictedPositions[i] - fluidData.PredictedPositions[j];

				float r2 = glm::dot(d, d);

				fluidTerm += poly6Kernel(r2, h2, coeff);

			});

		fluidTerm *= particleMass;

		float boundaryTerm = 0;

		if (fluidParameters.InfluencedByBoundaryParticles) 
		{
			ForEachBoundaryNeighbour(i, [&](int j) {

				glm::vec2 d = fluidData.PredictedPositions[i] - boundaryData.Positions[j];
				float r2 = glm::dot(d, d);

				boundaryTerm += poly6Kernel(r2, h2, coeff);
			});
		}

		boundaryTerm *= particleMass;

		fluidData.Densities[i] = fluidTerm + fluidParameters.Gamma1 * boundaryTerm;

	}
}

void PhysicsSolver2D::UpdateParticlePressures()
{
	const FluidParameters2D& fluidParameters = m_PhysicsData->FluidParameters;
	FluidData2D& fluidData = m_PhysicsData->FluidData;

	float stiffness = fluidParameters.Stiffness;
	float restDensity = fluidParameters.RestDensity;

	for (int i = 0; i < fluidData.size(); i++) {

		if (!fluidParameters.InfluencedByPressure) 
		{
			fluidData.Pressures[i] = 0;
			continue;
		}

		float pressure = stiffness * (fluidData.Densities[i] - restDensity);
		fluidData.Pressures[i] = fluidParameters.ClampPressure ? std::max(0.0f, pressure) : pressure;
	}
}

void PhysicsSolver2D::UpdateParticlePressureForceDensities()
{
	FluidData2D& fluidData = m_PhysicsData->FluidData;
	BoundaryData2D& boundaryData = m_PhysicsData->BoundaryData;
	FluidParameters2D& fluidParameters = m_PhysicsData->FluidParameters;

	float h = m_PhysicsData->FluidParameters.SmoothingRadius;
	float h2 = h * h;
	float h5 = h2 * h2 * h;
	float coeff = -30.0f / (PI * h5);
	float particleMass = m_PhysicsData->FluidParameters.ParticleMass;

	for (int i = 0; i < fluidData.size(); i++) {

		glm::vec2 fluidTerm{};

		ForEachFluidNeighbour(i, [&](int j) {

			glm::vec2 r = fluidData.PredictedPositions[i] - fluidData.PredictedPositions[j];
			float r2 = glm::dot(r, r);

			float symmetrisedPressure = fluidData.Pressures[i] / (fluidData.Densities[i] * fluidData.Densities[i]) + fluidData.Pressures[j] / (fluidData.Densities[j] * fluidData.Densities[j]);

			fluidTerm += symmetrisedPressure * spikyKernelGradient(r, r2, h, h2, coeff); 

			});

		fluidTerm *= particleMass;

		glm::vec2 boundaryTerm{};

		if (fluidParameters.InfluencedByBoundaryParticles)
		{

			ForEachBoundaryNeighbour(i, [&](int j) {

				glm::vec2 r = fluidData.PredictedPositions[i] - boundaryData.Positions[j];
				float r2 = glm::dot(r, r);

				boundaryTerm += spikyKernelGradient(r, r2, h, h2, coeff);

				});
		}

		boundaryTerm *= fluidData.Pressures[i] * 2 * particleMass / (fluidData.Densities[i] * fluidData.Densities[i]);

		fluidData.PressureForceDensities[i] = fluidData.Densities[i] * (-fluidTerm - fluidParameters.Gamma2 * boundaryTerm);
	}
}

void PhysicsSolver2D::UpdateParticleViscosityForceDensities()
{
	FluidData2D& fluidData = m_PhysicsData->FluidData;
	FluidParameters2D& fluidParameters = m_PhysicsData->FluidParameters;

	float h = fluidParameters.SmoothingRadius;
	float h2 = h * h;
	float h5 = h2 * h2 * h;
	float coeff = 40 / (PI * h5);
	float particleMass = fluidParameters.ParticleMass;

	for (int i = 0; i < fluidData.size(); i++) {

		if (!fluidParameters.InfluencedByViscousForce) 
		{
			fluidData.ViscousForceDensities[i] = glm::vec2(0);
			continue;
		}

		glm::vec2 summation{};

		ForEachFluidNeighbour(i, [&](int j) {

			glm::vec2 r = fluidData.PredictedPositions[i] - fluidData.PredictedPositions[j];
			float r2 = glm::dot(r, r);

			glm::vec2 symmetrisedVelocity = (fluidData.Velocities[j] - fluidData.Velocities[i]);

			summation += symmetrisedVelocity / fluidData.Densities[j] * viscosityLaplacianKernel2D(r2, h, h2, coeff);

			});

		fluidData.ViscousForceDensities[i] = fluidParameters.Viscosity * particleMass * summation;

	}

}

void PhysicsSolver2D::UpdateParticleSurfaceTensionForceDensities()
{


	FluidData2D& fluidData = m_PhysicsData->FluidData;
	const FluidParameters2D& fluidParameters = m_PhysicsData->FluidParameters;

	float h = fluidParameters.SmoothingRadius;
	float h2 = h * h;
	float h8 = h2 * h2 * h2 * h2;
	float gradientCoeff = -24.0f / (PI * h8);
	float laplacianCoeff = -48.0f / (PI * h8);

	

	for (int i = 0; i < fluidData.size(); i++) {

		if (!fluidParameters.InfluencedBySurfaceTension) {
			fluidData.SurfaceTensionForceDensities[i] = glm::vec2(0);
			fluidData.ColorFieldGradients[i] = glm::vec2(0);
			continue;
		}

		glm::vec2 gradientSummation{};
		float laplacianSummation = 0;

		ForEachFluidNeighbour(i, [&](int j) {

			glm::vec2 r = fluidData.PredictedPositions[i] - fluidData.PredictedPositions[j];
			float r2 = glm::dot(r, r);

			gradientSummation += (1 / fluidData.Densities[j]) * poly6KernelGradient(r, r2, h2, gradientCoeff);
			laplacianSummation += (1 / fluidData.Densities[j]) * poly6KernelLaplacian(r2, h2, laplacianCoeff);

			});

		glm::vec2 colorFieldGradient = fluidParameters.ParticleMass * gradientSummation;
		float colorFieldLaplacian = fluidParameters.ParticleMass * laplacianSummation;

		glm::vec2 n = colorFieldGradient;

		float l = fluidParameters.SurfaceTensionThreshold;

		if (glm::dot(n, n) > l * l) 
		{
			float kappa = -(colorFieldLaplacian) / glm::length(n);
			fluidData.SurfaceTensionForceDensities[i] = fluidParameters.TensionCoefficient * kappa * n;
			fluidData.ColorFieldGradients[i] = n;
		}
		else 
		{
			fluidData.SurfaceTensionForceDensities[i] = glm::vec2(0);
			fluidData.ColorFieldGradients[i] = glm::vec2(0);
		}
	}
}

void PhysicsSolver2D::UpdateActualProperties(double timeStep)
{
	float dt = (float)timeStep;
	FluidData2D& fluidData = m_PhysicsData->FluidData;

	for (int i = 0; i < fluidData.size(); i++) {

		glm::vec2 f_i = fluidData.RecalculateResultantForceDensity(i); // pressure + viscous only
		fluidData.Accelerations[i] = f_i / fluidData.Densities[i];
		fluidData.Velocities[i] = fluidData.PredictedVelocities[i] + dt * fluidData.Accelerations[i];
		fluidData.Positions[i] += dt * fluidData.Velocities[i];

		DetectBoundaryCollision(i);
	}
}

void PhysicsSolver2D::DetectBoundaryCollision(size_t i)
{
	FluidData2D& fluidData = m_PhysicsData->FluidData;
	const BoundingBox2D& bounds = m_PhysicsData->BoundaryParameters.ParticleDomain;

	if (fluidData.Positions[i].y - FluidParticleRadius <= bounds.ymin())
	{
		fluidData.Positions[i].y = FluidParticleRadius + bounds.ymin();
		fluidData.Velocities[i].y = -fluidData.Velocities[i].y * CollisionDampingFactor;
	}
	else if (fluidData.Positions[i].y + FluidParticleRadius >= bounds.ymax())
	{
		fluidData.Positions[i].y = bounds.ymax() - FluidParticleRadius;
		fluidData.Velocities[i].y = -fluidData.Velocities[i].y * CollisionDampingFactor;
	}

	if (fluidData.Positions[i].x - FluidParticleRadius <= bounds.xmin())
	{
		fluidData.Positions[i].x = FluidParticleRadius + bounds.xmin();
		fluidData.Velocities[i].x = -fluidData.Velocities[i].x * CollisionDampingFactor;
	}
	else if (fluidData.Positions[i].x + FluidParticleRadius >= bounds.xmax())
	{
		fluidData.Positions[i].x = bounds.xmax() - FluidParticleRadius;
		fluidData.Velocities[i].x = -fluidData.Velocities[i].x * CollisionDampingFactor;
	}
}

glm::vec2 PhysicsSolver2D::getResultantPredictionForce()
{
	const FluidParameters2D& fluidParameters = m_PhysicsData->FluidParameters;

	return fluidParameters.InfluencedByGravity ? glm::vec2(0, Gravity) : glm::vec2(0);
}

void PhysicsSolver2D::updateBoundaryParticleSpatialHashGrid()
{
	float h = m_PhysicsData->FluidParameters.SmoothingRadius;
	BoundaryData2D& boundaryData = m_PhysicsData->BoundaryData;

	m_BoundaryCellEntries.resize(boundaryData.size());
	m_BoundaryCellStarts.assign(boundaryData.size(), UINT32_MAX);

	for (int i = 0; i < m_BoundaryCellEntries.size(); i++) {

		int cellX = std::floor(boundaryData.Positions[i].x / h);
		int cellY = std::floor(boundaryData.Positions[i].y / h);

		uint32_t key = hashCell(cellX, cellY, (uint32_t)boundaryData.size());

		m_BoundaryCellEntries[i].first = key;
		m_BoundaryCellEntries[i].second = i;

	}

	std::sort(m_BoundaryCellEntries.begin(), m_BoundaryCellEntries.end());

	uint32_t lastSeenNum = -1;

	for (int i = 0; i < m_BoundaryCellEntries.size(); i++) {
		if (m_BoundaryCellEntries[i].first != lastSeenNum) {
			m_BoundaryCellStarts[m_BoundaryCellEntries[i].first] = i;
			lastSeenNum = m_BoundaryCellEntries[i].first;
		}
	}
}

void PhysicsSolver2D::updateFluidParticleSpatialHashGrid()
{
	float h = m_PhysicsData->FluidParameters.SmoothingRadius;
	FluidData2D& fluidData = m_PhysicsData->FluidData;

	m_FluidCellEntries.resize(fluidData.size());
	m_FluidCellStarts.assign(fluidData.size(), UINT32_MAX);

	for (int i = 0; i < m_FluidCellEntries.size(); i++) {

		int cellX = std::floor(fluidData.PredictedPositions[i].x / h);
		int cellY = std::floor(fluidData.PredictedPositions[i].y / h);

		uint32_t key = hashCell(cellX, cellY, (uint32_t)fluidData.size());

		m_FluidCellEntries[i].first = key;
		m_FluidCellEntries[i].second = i;

	}

	std::sort(m_FluidCellEntries.begin(), m_FluidCellEntries.end());

	uint32_t lastSeenNum = -1;

	for (int i = 0; i < m_FluidCellEntries.size(); i++) {
		if (m_FluidCellEntries[i].first != lastSeenNum) {
			m_FluidCellStarts[m_FluidCellEntries[i].first] = i;
			lastSeenNum = m_FluidCellEntries[i].first;
		}
	}
}

void PhysicsSolver2D::updateFluidNeighborLists()
{
	FluidData2D& fluidData = m_PhysicsData->FluidData;
	if (fluidData.empty()) return;
	float h = m_PhysicsData->FluidParameters.SmoothingRadius;

	m_FluidNeighborIndices.clear();
	m_FluidNeighborOffsets.clear();
	m_FluidNeighborIndices.reserve(32 * fluidData.size());
	m_FluidNeighborOffsets.resize(fluidData.size() + 1);

	for (int i = 0; i < fluidData.size(); i++) {


		m_FluidNeighborOffsets[i] = m_FluidNeighborIndices.size();

		int cellX = std::floor(fluidData.PredictedPositions[i].x / h);
		int cellY = std::floor(fluidData.PredictedPositions[i].y / h);

		uint32_t searchedKeys[9];
		int searchedKeyCount = 0;

		for (int rowOffset = -1; rowOffset <= 1; rowOffset++) {
			for (int colOffset = -1; colOffset <= 1; colOffset++) {
				int cellToSearchX = cellX + rowOffset;
				int cellToSearchY = cellY + colOffset;

				uint32_t cellKey = hashCell(cellToSearchX, cellToSearchY, (uint32_t)fluidData.size());

				bool alreadySearched = false;
				for (int k = 0; k < searchedKeyCount; k++) {
					if (searchedKeys[k] == cellKey) {
						alreadySearched = true;
						break;
					}
				}
				if (alreadySearched) continue;

				searchedKeys[searchedKeyCount++] = cellKey;

				uint32_t startParticleIndex = m_FluidCellStarts[cellKey];

				for (uint32_t lookUpIndex = startParticleIndex; lookUpIndex < m_FluidCellEntries.size(); lookUpIndex++) {

					if (m_FluidCellEntries[lookUpIndex].first != cellKey) break;

					uint32_t neighborIndex = m_FluidCellEntries[lookUpIndex].second;

					glm::vec2 r = fluidData.PredictedPositions[i] - fluidData.PredictedPositions[neighborIndex];
					float r2 = glm::dot(r, r);

					if (r2 < h * h)
						m_FluidNeighborIndices.push_back(neighborIndex);

				}

			}
		}

	}

	m_FluidNeighborOffsets[fluidData.size()] = m_FluidNeighborIndices.size();
}

void PhysicsSolver2D::updateBoundaryNeighborLists()
{
	FluidData2D& fluidData = m_PhysicsData->FluidData;
	BoundaryData2D& boundaryData = m_PhysicsData->BoundaryData;

	if (fluidData.empty()) return;
	float h = m_PhysicsData->FluidParameters.SmoothingRadius;

	m_BoundaryNeighborIndices.clear();
	m_BoundaryNeighborOffsets.clear();
	m_BoundaryNeighborIndices.reserve(32 * boundaryData.size());
	m_BoundaryNeighborOffsets.resize(fluidData.size() + 1);

	for (int i = 0; i < fluidData.size(); i++) {

		m_BoundaryNeighborOffsets[i] = m_BoundaryNeighborIndices.size();

		if (boundaryData.empty()) continue;

		int cellX = std::floor(fluidData.PredictedPositions[i].x / h);
		int cellY = std::floor(fluidData.PredictedPositions[i].y / h);

		uint32_t searchedKeys[9];
		int searchedKeyCount = 0;

		for (int rowOffset = -1; rowOffset <= 1; rowOffset++) {
			for (int colOffset = -1; colOffset <= 1; colOffset++) {
				int cellToSearchX = cellX + rowOffset;
				int cellToSearchY = cellY + colOffset;

				uint32_t cellKey = hashCell(cellToSearchX, cellToSearchY, (uint32_t)boundaryData.size());

				bool alreadySearched = false;
				for (int k = 0; k < searchedKeyCount; k++) {
					if (searchedKeys[k] == cellKey) {
						alreadySearched = true;
						break;
					}
				}
				if (alreadySearched) continue;

				searchedKeys[searchedKeyCount++] = cellKey;

				uint32_t startParticleIndex = m_BoundaryCellStarts[cellKey];

				for (uint32_t lookUpIndex = startParticleIndex; lookUpIndex < m_BoundaryCellEntries.size(); lookUpIndex++) {

					if (m_BoundaryCellEntries[lookUpIndex].first != cellKey) break;

					uint32_t neighborIndex = m_BoundaryCellEntries[lookUpIndex].second;

					glm::vec2 r = fluidData.PredictedPositions[i] - boundaryData.Positions[neighborIndex];
					float r2 = glm::dot(r, r);

					if (r2 < h * h)
						m_BoundaryNeighborIndices.push_back(neighborIndex);

				}

			}
		}

	}

	m_BoundaryNeighborOffsets[fluidData.size()] = m_BoundaryNeighborIndices.size();
}

void PhysicsSolver2D::updateGammaCorrectionCoefficients()
{
	GammaTemplate templ = generateGammaCorrectionTemplate();

	updateGamma1(templ);
	updateGamma2(templ);

}
 
uint32_t PhysicsSolver2D::hashCell(int x, int y, uint32_t n) {
	constexpr uint32_t p1 = 73856093u;
	constexpr uint32_t p2 = 19349663u;

	uint32_t key = ((uint32_t)x * p1) ^ ((uint32_t)y * p2);

	return key % n;
}

GammaTemplate PhysicsSolver2D::generateGammaCorrectionTemplate()
{
	//setup template, then compute coefficients.

	GammaTemplate templ;

	const FluidParameters2D& fluidParameters = m_PhysicsData->FluidParameters;
	float d = fluidParameters.ParticleSpacing;

	int K = std::ceil(fluidParameters.SmoothingRadius / fluidParameters.ParticleSpacing) + 1;

	templ.BoundaryPositions.push_back({ 0, 0 });

	//push the boundary particles first
	for (int k = 1; k <= K; k++) {
		templ.BoundaryPositions.push_back({ k * d, 0 });
		templ.BoundaryPositions.push_back({ -k * d, 0});
	}

	//push the fluid particles next. test particle is 1 above wall, so use K+1
	for (int row = 1; row <= K + 1; row++) {
		templ.FluidPositions.push_back({ 0, row * d});

		for (int k = 1; k <= K; k++) {
			templ.FluidPositions.push_back({ k * d, row * d});
			templ.FluidPositions.push_back({ -k * d, row * d});
		}
	}

	return templ;
}

void PhysicsSolver2D::updateGamma1(const GammaTemplate& templ)
{
	FluidParameters2D& fluidParameters = m_PhysicsData->FluidParameters;

	float d = fluidParameters.ParticleSpacing;
	float h = fluidParameters.SmoothingRadius;
	float h2 = h * h;
	float h8 = h2 * h2 * h2 * h2;
	float coeff = 4.0f / (PI * h8);
	float particleMass = fluidParameters.ParticleMass;

	float c1 = 1 / (d * d);

	float c2 = 0;

	for (int i = 0; i < templ.FluidPositions.size(); i++) {

		glm::vec2 r = templ.FluidPositions[0] - templ.FluidPositions[i];
		float r2 = glm::dot(r, r);

		c2 += poly6Kernel(r2, h2, coeff);
	}

	float c3 = 0;

	for (int i = 0; i < templ.BoundaryPositions.size(); i++) {

		glm::vec2 r = templ.FluidPositions[0] - templ.BoundaryPositions[i];
		float r2 = glm::dot(r, r);

		c3 += poly6Kernel(r2, h2, coeff);
	}

	fluidParameters.Gamma1 = (c1 - c2) / c3;
}

void PhysicsSolver2D::updateGamma2(const GammaTemplate& templ)
{
	FluidParameters2D& fluidParameters = m_PhysicsData->FluidParameters;

	float h = fluidParameters.SmoothingRadius;
	float h2 = h * h;
	float h5 = h2 * h2 * h;
	float h8 = h2 * h2 * h2 * h2;
	float coeff = -30.0f / (PI * h5);

	glm::vec2 c1 = {};


	for (int i = 0; i < templ.FluidPositions.size(); i++) {

		glm::vec2 r = templ.FluidPositions[0] - templ.FluidPositions[i];
		float r2 = glm::dot(r, r);

		c1 += spikyKernelGradient(r, r2, h, h2, coeff);

	}

	glm::vec2 c2{};

	for (int i = 0; i < templ.BoundaryPositions.size(); i++) {

		glm::vec2 r = templ.FluidPositions[0] - templ.BoundaryPositions[i];
		float r2 = glm::dot(r, r);

		c2 += spikyKernelGradient(r, r2, h, h2, coeff);
	}

	float numerator = glm::dot(c1, c2);
	float denominator = glm::dot(c2, c2);

	fluidParameters.Gamma2 = -numerator / denominator;

}

float PhysicsSolver2D::poly6Kernel(float r2, float h2, float coeff)
{
	if (r2 >= h2) return 0.0f;

	float diff = h2 - r2;

	return coeff * diff * diff * diff;
}

glm::vec2 PhysicsSolver2D::poly6KernelGradient(glm::vec2 r, float r2, float h2, float coeff)
{
	if (r2 >= h2) return glm::vec2(0);

	float diff = h2 - r2;

	return coeff * diff * diff * r;
}

float PhysicsSolver2D::poly6KernelLaplacian(float r2, float h2, float coeff)
{
	if (r2 >= h2) return 0.0f;

	float diff = h2 - r2;

	return coeff * diff * (h2 - 3.0f * r2);
}

glm::vec2 PhysicsSolver2D::spikyKernelGradient(glm::vec2 r, float r2, float h, float h2, float coeff)
{
	if (r2 == 0.0f || r2 >= h2) return glm::vec2(0);

	float dst = std::sqrt(r2);

	float diff = h - dst;

	return coeff * diff * diff * (r / dst);
}

float PhysicsSolver2D::viscosityLaplacianKernel2D(float r2, float h, float h2, float coeff)
{
	if (r2 == 0.0f || r2 >= h2) return 0.0;

	float dst = std::sqrt(r2);
	float diff = h - dst;

	return coeff * diff;
}

uint32_t PhysicsSolver2D::getMaxForceNorm2()
{
	const FluidData2D& fluidData = m_PhysicsData->FluidData;

	float max = 0;

	for (int i = 0; i < fluidData.size(); i++) {
		max = std::max(max, glm::dot(fluidData.ResultantForceDensities[i], fluidData.ResultantForceDensities[i]));
	} 

	return std::bit_cast<uint32_t>(max);
}

unsigned int PhysicsSolver2D::getNextPowerOfTwo(size_t num)
{
	size_t paddedCount = 1;
	while (paddedCount < num)
		paddedCount *= 2;

	return paddedCount;
}



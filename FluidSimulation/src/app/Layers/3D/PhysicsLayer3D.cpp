#include "PhysicsLayer3D.h"

PhysicsLayer3D::PhysicsLayer3D(std::shared_ptr<PhysicsData3D> initialState, double fixedTimeStep) 
	: m_PhysicsState(initialState), m_FixedTimeStep(fixedTimeStep), m_TimeAccumulator(0.0)
{
	if (!m_PhysicsState)
		m_PhysicsState = std::make_shared<PhysicsData3D>();

	m_Solver = std::make_shared<PhysicsSolver3D>(m_PhysicsState);
}

PhysicsLayer3D::~PhysicsLayer3D()
{

}

void PhysicsLayer3D::OnUpdate(double deltaTime)
{
	m_TimeAccumulator += deltaTime;

	while (m_TimeAccumulator >= m_FixedTimeStep)
	{
		m_Solver->Update(m_FixedTimeStep);
		m_TimeAccumulator -= m_FixedTimeStep;
	}
}

std::shared_ptr<PhysicsData3D> PhysicsLayer3D::GetPhysicsState() const
{
	return m_PhysicsState;
}

void PhysicsLayer3D::SetFixedTimeStep(double timeStep)
{
	m_FixedTimeStep = timeStep;
}

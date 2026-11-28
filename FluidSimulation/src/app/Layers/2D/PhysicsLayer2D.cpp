#include "PhysicsLayer2D.h"
#include "../../Physics/2D/PhysicsSolver2D.h"

PhysicsLayer2D::PhysicsLayer2D(std::shared_ptr<PhysicsData2D> initialState, double fixedTimeStep)
	: m_PhysicsState(initialState), m_FixedTimeStep(fixedTimeStep), m_TimeAccumulator(0.0)
{
	if (!m_PhysicsState)
		m_PhysicsState = std::make_shared<PhysicsData2D>();

	m_Solver = std::make_shared<PhysicsSolver2D>(m_PhysicsState);
}

PhysicsLayer2D::~PhysicsLayer2D()
{
}

void PhysicsLayer2D::OnUpdate(double deltaTime)
{
	m_TimeAccumulator += deltaTime;

	while (m_TimeAccumulator >= m_FixedTimeStep)
	{
		m_Solver->Update(m_FixedTimeStep);
		m_TimeAccumulator -= m_FixedTimeStep;
	}
}

std::shared_ptr<PhysicsData2D> PhysicsLayer2D::GetPhysicsState() const
{
	return m_PhysicsState;
}

void PhysicsLayer2D::SetFixedTimeStep(double timeStep)
{
	m_FixedTimeStep = timeStep;
}

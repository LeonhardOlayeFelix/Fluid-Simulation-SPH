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
	constexpr int MaxStepsPerFrame = 10;

	m_TimeAccumulator += deltaTime;

	m_Solver->BeginFrame(m_FixedTimeStep);

	int steps = 0;
	while (m_TimeAccumulator >= m_FixedTimeStep && steps < MaxStepsPerFrame)
	{
		m_Solver->Update(m_FixedTimeStep);
		m_TimeAccumulator -= m_FixedTimeStep;
		steps++;
	}

	if (steps == MaxStepsPerFrame)
		m_TimeAccumulator = 0.0;
}

std::shared_ptr<PhysicsData3D> PhysicsLayer3D::GetPhysicsState() const
{
	return m_PhysicsState;
}

void PhysicsLayer3D::SetFixedTimeStep(double timeStep)
{
	m_FixedTimeStep = timeStep;
}

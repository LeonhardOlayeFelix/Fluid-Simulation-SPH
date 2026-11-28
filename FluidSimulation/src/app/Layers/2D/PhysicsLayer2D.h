#pragma once
#include <memory>
#include "../../../core/Layer.h"
#include "../../Data/2D/SceneData2D.h"

class PhysicsSolver2D;

class PhysicsLayer2D : public Layer
{
public:
	PhysicsLayer2D(std::shared_ptr<PhysicsData2D> initialState, double fixedTimeStep = 1.0 / 160.0);

	~PhysicsLayer2D();

	void OnUpdate(double deltaTime);

	std::shared_ptr<PhysicsData2D> GetPhysicsState() const;
	void SetFixedTimeStep(double timeStep);
	double GetFixedTimeStep() const { return m_FixedTimeStep; }

private:
	double m_TimeAccumulator = 0.0;
	double m_FixedTimeStep;
	std::shared_ptr<PhysicsData2D> m_PhysicsState;
	std::shared_ptr<PhysicsSolver2D> m_Solver;
};

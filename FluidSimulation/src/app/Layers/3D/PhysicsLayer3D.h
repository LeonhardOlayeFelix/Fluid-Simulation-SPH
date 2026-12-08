#pragma once
#include <memory>
#include "../../../core/Layer.h"
#include "../../Data/3D/SceneData3D.h"
#include "../../Physics/3D/PhysicsSolver3D.h"

class PhysicsSolver3D;

class PhysicsLayer3D : public Layer
{
public:
	PhysicsLayer3D(std::shared_ptr<PhysicsData3D> initialState, double fixedTimeStep = 1.0 / 280);

	~PhysicsLayer3D();

	void OnUpdate(double deltaTime);

	std::shared_ptr<PhysicsData3D> GetPhysicsState() const;
	void SetFixedTimeStep(double timeStep);
	double GetFixedTimeStep() const { return m_FixedTimeStep; }

private:
	double m_TimeAccumulator = 0.0;
	double m_FixedTimeStep;
	std::shared_ptr<PhysicsData3D> m_PhysicsState;
	std::shared_ptr<PhysicsSolver3D> m_Solver;
};


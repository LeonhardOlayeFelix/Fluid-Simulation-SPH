#pragma once
#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <memory>

#include "../../core/Layer.h"
#include "../Data/SceneData3D.h"


struct ParticleInspectorSnapshot
{
	glm::vec4 position{}, velocity{}, acceleration{}, pressureForce{}, viscousForce{}, colorFieldGradient{};
	float density = 0.0f, pressure = 0.0f;
};

class EditorLayer : public Layer
{
private:
	std::shared_ptr<SceneData3D> m_SceneData3D;
	ParticleInspectorSnapshot m_Snapshot;
	double m_LastRefreshTime = 0.0;
	double m_GPUSnapshotRefreshFrequency = 1.0;

public:
	EditorLayer(std::shared_ptr<SceneData3D> sceneData) : m_SceneData3D(sceneData) {};

	virtual ~EditorLayer() override;

	virtual void OnUpdate(double ts) override;
	virtual void OnRender() override;

	void DrawViewport();

	void DrawControlsPanels3D();
	void DrawSimulationControlsControlPanel3D();
	void DrawVisualisationControlPanel3D();
	void DrawInspector3D();
	void DrawStats3D();

private:
	void BeginFrame();
	void EndFrame();
	void Destroy();

	bool shouldRefresh();
	void refreshParticleInspectorSnapshot();
};


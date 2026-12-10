#pragma once
#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <memory>

#include "../../core/Layer.h"
#include "../Data/SceneData3D.h"

enum class EditorMode { Mode2D, Mode3D };

class EditorLayer : public Layer
{
private:
	std::shared_ptr<SceneData3D> m_SceneData3D;

public:
	EditorLayer(std::shared_ptr<SceneData3D> sceneData);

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
};
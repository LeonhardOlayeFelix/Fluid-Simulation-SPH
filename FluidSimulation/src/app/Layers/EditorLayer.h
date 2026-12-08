#pragma once
#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <memory>

#include "../../core/Layer.h"
#include "../Data/AllSceneData.h"
#include "2D/RenderLayer2D.h"

enum class EditorMode { Mode2D, Mode3D };

class EditorLayer : public Layer
{
private:
	std::shared_ptr<AllSceneData> m_SceneData;
	std::shared_ptr<SceneData2D> m_SceneData2D;
	std::shared_ptr<SceneData3D> m_SceneData3D;

	EditorMode m_ActiveMode = EditorMode::Mode2D;

public:
	EditorLayer(std::shared_ptr<AllSceneData> sceneData);

	virtual ~EditorLayer() override;

	virtual void OnUpdate(double ts) override;
	virtual void OnRender() override;

	void DrawViewport();

	void DrawControlsPanels2D();
	void DrawSimulationControlsControlPanel2D();
	void DrawVisualisationControlPanel2D();
	void DrawInspector2D();
	void DrawStats2D();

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
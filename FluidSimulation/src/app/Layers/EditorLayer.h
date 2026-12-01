#pragma once
#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <memory>

#include "../../core/Layer.h"
#include "../Data/2D/SceneData2D.h"
#include "2D/RenderLayer2D.h"

class EditorLayer : public Layer
{
private:
	std::shared_ptr<SceneData2D> m_SceneData;

public:
	EditorLayer(std::shared_ptr<SceneData2D> sceneData);

	virtual ~EditorLayer() override;

	virtual void OnUpdate(double ts) override;
	virtual void  OnRender() override;
	void  DrawViewport();
	void DrawViewportImage(unsigned int textureId);
	void  DrawControlsPanels();
	void  DrawSimulationControlsControlPanel();
	void  DrawVisualisationControlPanel();
	void  DrawInspector();
	void  DrawStats();

private:
	void BeginFrame();
	void EndFrame();
	void Destroy();
};


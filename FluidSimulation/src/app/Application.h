#pragma once
#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <string>
#include <memory>

#include "Window.h"
#include "Layers/EditorLayer.h"

#include "Layers/RenderLayer3D.h"
#include "Layers/PhysicsLayer3D.h"

#include "Data/SceneData3D.h"

struct ApplicationSpec {
	std::string Title;
	WindowSpec WinSpec;

};


class Application
{
public:
	Application(ApplicationSpec appSpec);

	void Run();
	static Application* Get();
	double GetTime();

	inline std::shared_ptr<Window> GetWindow() { return m_Window; };

private:
	static Application* s_Application;

	ApplicationSpec m_AppSpec;
	std::shared_ptr<Window> m_Window;

	std::shared_ptr<SceneData3D> m_SceneData;

	std::shared_ptr<PhysicsLayer3D> m_PhysicsLayer3D;
	std::shared_ptr<RenderLayer3D> m_RenderLayer3D;
	std::shared_ptr<EditorLayer> m_EditorLayer;

	void initLogger();
	void initWindow();
	void initImGui();



};


#include "Application.h"

#include "../vendor/imgui/imgui.h"
#include "../vendor/imgui/imgui_impl_glfw.h"
#include "../vendor/imgui/imgui_impl_opengl3.h"

#include "../core/Log.h"

Application* Application::s_Application = nullptr;

Application::Application(ApplicationSpec appSpec) : m_AppSpec(appSpec)
{
    s_Application = this;

    initLogger();
    initWindow();
    initImGui();


    m_SceneData = std::make_shared<AllSceneData>();

    m_PhysicsLayer2D = std::make_shared<PhysicsLayer2D>(m_SceneData->Get2D()->PhysicsData2D);
    m_RenderLayer2D = std::make_shared<RenderLayer2D>(m_SceneData->Get2D());

    m_PhysicsLayer3D = std::make_shared<PhysicsLayer3D>(m_SceneData->Get3D()->PhysicsData3D);
    m_RenderLayer3D = std::make_shared<RenderLayer3D>(m_SceneData->Get3D());
    m_EditorLayer = std::make_shared<EditorLayer>(m_SceneData);

    RenderCommand::Init();
}

void Application::Run()
{
    double lastFrame = 0.0f;

    while (!m_Window->ShouldClose()) {

        double timeStep = GetTime() - lastFrame;
        lastFrame = GetTime();

        m_PhysicsLayer2D->OnUpdate(timeStep);
        m_PhysicsLayer3D->OnUpdate(timeStep);
        m_RenderLayer2D->OnUpdate(timeStep);
        m_RenderLayer3D->OnUpdate(timeStep);
        m_EditorLayer->OnUpdate(timeStep);

        glClear(GL_COLOR_BUFFER_BIT);

        m_RenderLayer2D->OnRender();
        m_RenderLayer3D->OnRender();
        m_EditorLayer->OnRender();

        m_Window->Update();

    }
}

Application* Application::Get()
{
    return s_Application;
}

double Application::GetTime()
{
    return glfwGetTime();
}

void Application::initLogger()
{
	Log::init();
}

void Application::initWindow()
{
    if (!glfwInit()) {
        SPHCRITICAL("Failed to initialise GLFW");
        return;
    }

    m_Window = std::make_shared<Window>(m_AppSpec.WinSpec);
    m_Window->Create();
}

void Application::initImGui()
{
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;

    ImGui_ImplGlfw_InitForOpenGL(m_Window->Handle(), true);
    ImGui_ImplOpenGL3_Init();
}

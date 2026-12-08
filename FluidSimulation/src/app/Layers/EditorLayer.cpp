#include "EditorLayer.h"
#include "../Application.h"
#include "../Physics/2D/PhysicsSolver2D.h"
#include "../../vendor/imgui/imgui.h"
#include "../../vendor/imgui/imgui_impl_glfw.h"
#include "../../vendor/imgui/imgui_impl_opengl3.h"

EditorLayer::EditorLayer(std::shared_ptr<AllSceneData> sceneData) : m_SceneData(sceneData), m_SceneData2D(sceneData->Get2D()), m_SceneData3D(sceneData->Get3D())
{
}

EditorLayer::~EditorLayer()
{
    Destroy();
}

void EditorLayer::OnUpdate(double ts)
{

}

void EditorLayer::OnRender()
{
    BeginFrame();

    ImGui::DockSpaceOverViewport(0, ImGui::GetMainViewport(), ImGuiDockNodeFlags_PassthruCentralNode);

    DrawViewport();

    if (m_ActiveMode == EditorMode::Mode2D)
    {
        DrawControlsPanels2D();
        DrawInspector2D();
        DrawStats2D();
    }
    else
    {
        DrawControlsPanels3D();
        DrawInspector3D();
        DrawStats3D();
    }

    EndFrame();
}

void EditorLayer::DrawViewport()
{
    ImGui::Begin("Viewport");

    if (ImGui::BeginTabBar("ViewportTabs"))
    {
        if (ImGui::BeginTabItem("2D"))
        {
            m_ActiveMode = EditorMode::Mode2D;

            auto oldSize = m_SceneData2D->Viewport.size();
            auto currSize = ImGui::GetContentRegionAvail();
            if (currSize.x != oldSize.x || currSize.y != oldSize.y) {
                m_SceneData2D->ContentRegionAvailValue = glm::vec2{ currSize.x, currSize.y };
                m_SceneData2D->ImGuiViewportSizeChanged = true;
            }

            ImGui::Image(reinterpret_cast<void*>((intptr_t)m_SceneData2D->FramebufferTextureId), currSize, ImVec2(0, 1), ImVec2(1, 0));

            ImGui::EndTabItem();
        }

        if (ImGui::BeginTabItem("3D"))
        {
            m_ActiveMode = EditorMode::Mode3D;

            auto oldSize = m_SceneData3D->Viewport.size();
            auto currSize = ImGui::GetContentRegionAvail();
            if (currSize.x != oldSize.x || currSize.y != oldSize.y) {
                m_SceneData3D->ContentRegionAvailValue = glm::vec2{ currSize.x, currSize.y };
                m_SceneData3D->ImGuiViewportSizeChanged = true;
            }

            ImGui::Image(reinterpret_cast<void*>((intptr_t)m_SceneData3D->FramebufferTextureId), currSize, ImVec2(0, 1), ImVec2(1, 0));

            ImGui::EndTabItem();
        }

        ImGui::EndTabBar();
    }

    ImGui::End();
}

//2D

void EditorLayer::DrawControlsPanels2D()
{
    DrawSimulationControlsControlPanel2D();
    DrawVisualisationControlPanel2D();
}

void EditorLayer::DrawSimulationControlsControlPanel2D()
{
    ImGui::Begin("Simulation Controls");
    ImGui::PushItemWidth(100);

    PhysicsData2D& state = *m_SceneData2D->PhysicsData2D;
    FluidParameters2D& fluidParameters = state.FluidParameters;

    //scene setup: initial particle layout
    if (ImGui::CollapsingHeader("Setup", ImGuiTreeNodeFlags_DefaultOpen))
    {
        bool a = ImGui::DragInt("Count", &fluidParameters.FluidParticleCount, 1.0, 1, 1000000);

        if (ImGui::Button("Set") || (a && !fluidParameters.SimulationRunning))
        {
            m_SceneData2D->InGridFormation = true;
            state.OrganiseFluidParticles(fluidParameters.FluidParticleCount, fluidParameters.ParticleSpacing);

            if (fluidParameters.SimulationRunning)
                m_SceneData2D->PhysicsData2D->ReinitGPUBuffers = true;
        }
    }

    //fluid's physical parameters
    if (ImGui::CollapsingHeader("Fluid (SPH)", ImGuiTreeNodeFlags_DefaultOpen))
    {
        ImGui::SeparatorText("Influences");
        ImGui::Checkbox("Influenced by Gravity", &fluidParameters.InfluencedByGravity);
        ImGui::Checkbox("Influenced by Pressure", &fluidParameters.InfluencedByPressure);
        ImGui::Checkbox("Influenced by Surface Tension", &fluidParameters.InfluencedBySurfaceTension);
        ImGui::Checkbox("Influenced by Boundary Particles", &fluidParameters.InfluencedByBoundaryParticles);
        ImGui::Checkbox("Influenced by Viscous Force", &fluidParameters.InfluencedByViscousForce);

        ImGui::SeparatorText("Coefficients");
        ImGui::DragFloat("Stiffness (k)", &fluidParameters.Stiffness, 1000, 1000, 10000000);
        ImGui::DragFloat("Viscosity (v)", &fluidParameters.Viscosity, 1000, 0, 10000000);
        ImGui::DragFloat("Tension (o)", &fluidParameters.TensionCoefficient, 1000, 0, 10000000);

        ImGui::SeparatorText("Other ");
        bool changedRestDensity = ImGui::DragFloat("Rest Density (p0)", &fluidParameters.RestDensity, 1, 1.0, 100.0);
        bool changedSpacing = ImGui::DragFloat("Particle Spacing (d)", &fluidParameters.ParticleSpacing, 0.1f, 1.0f, 30.0f);
        ImGui::DragFloat("Surface Tension Threshold (l)", &fluidParameters.SurfaceTensionThreshold, 0.0001, 0.0001, 0.1);
        ImGui::Checkbox("Clamp Pressure (>0)", &fluidParameters.ClampPressure);

        if (changedSpacing || changedRestDensity)
        {
            fluidParameters.ParticleMass = fluidParameters.RestDensity * fluidParameters.ParticleSpacing * fluidParameters.ParticleSpacing;
            fluidParameters.SmoothingRadius = 2.50f * fluidParameters.ParticleSpacing;
            fluidParameters.SurfaceTensionThreshold = 0.75 / fluidParameters.SmoothingRadius;

            state.OrganiseBoundaryParticles();

            if (!fluidParameters.SimulationRunning)
                state.OrganiseFluidParticles(fluidParameters.FluidParticleCount, fluidParameters.ParticleSpacing);
        }

        ImGui::SeparatorText("Derived");
        ImGui::BeginDisabled();
        ImGui::DragFloat("Particle Mass (m)", &fluidParameters.ParticleMass);
        ImGui::DragFloat("Smoothing Radius (h)", &fluidParameters.SmoothingRadius, 1, 0, 0, "%.1f");
        ImGui::DragFloat("Gamma Correction 1 (γ1)", &fluidParameters.Gamma1);
        ImGui::DragFloat("Gamma Correction 2 (γ2)", &fluidParameters.Gamma2);
        ImGui::EndDisabled();
    }

    //simulation
    if (ImGui::CollapsingHeader("State", ImGuiTreeNodeFlags_DefaultOpen))
    {
        if (ImGui::Button(fluidParameters.SimulationRunning ? "Pause Simulation" : "Begin Simulation"))
        {
            m_SceneData2D->InGridFormation = false;
            fluidParameters.SimulationRunning = !fluidParameters.SimulationRunning;

            if (fluidParameters.SimulationRunning)
                m_SceneData2D->PhysicsData2D->ReinitGPUBuffers = true;
        }

        if (!fluidParameters.SimulationRunning)
        {
            ImGui::Checkbox("Use Compute Shader", &m_SceneData2D->PhysicsData2D->UseComputeShader);
        }
    }

    ImGui::PopItemWidth();
    ImGui::End();
}

void EditorLayer::DrawVisualisationControlPanel2D()
{
    //visualisation... no effect on physics
    ImGui::Begin("Visualisation Controls");
    ImGui::PushItemWidth(100);
    if (ImGui::CollapsingHeader("Visualisation", ImGuiTreeNodeFlags_DefaultOpen))
    {
        ImGui::SeparatorText("Fluid Particles");
        ImGui::Checkbox("Match Fluid Particle Size to Spacing", &m_SceneData2D->MatchBallSizeToSpacing);
        ImGui::BeginDisabled(m_SceneData2D->MatchBallSizeToSpacing);
        ImGui::DragFloat("Fluid Particle Radius", &PhysicsSolver2D::FluidParticleRadius, 0.1f, 0.1f, 50.0f);
        ImGui::EndDisabled();

        ImGui::SeparatorText("Overlays");
        ImGui::Checkbox("Show Pressure Force", &m_SceneData2D->ShowForceArrow);

        ImGui::SeparatorText("Boundary");
        ImGui::Checkbox("Show Boundary", &m_SceneData2D->ShowParticleDomain);
        ImGui::Checkbox("Show Boundary Particles", &m_SceneData2D->ShowBoundaryParticles);
        if (m_SceneData2D->ShowBoundaryParticles)
            ImGui::DragFloat("Boundary Particle Radius", &PhysicsSolver2D::BoundaryParticleRadius, 0.1f, 0.1f, 50.0f);

        ImGui::SeparatorText("Shading");
        static const char* particleShaderNames[] = { "Plain Shader", "Specimen Shader", "Velocity Shader", "Surface Tension Shader" };

        ImGui::PushItemWidth(200);
        int shaderIndex = (int)m_SceneData2D->FluidParticleShader;
        if (ImGui::Combo("Fluid Shader", &shaderIndex, particleShaderNames, IM_ARRAYSIZE(particleShaderNames)))
            m_SceneData2D->FluidParticleShader = (FluidParticleShaderTypes)shaderIndex;
        ImGui::PopItemWidth();

        if (shaderIndex == (int)FluidParticleShaderTypes::PlainShader)
        {
            ImGui::PushItemWidth(200);
            ImGui::ColorEdit3("Fluid Particle Color", glm::value_ptr(m_SceneData2D->PlainParticleColor), ImGuiColorEditFlags_PickerHueWheel);
            ImGui::PopItemWidth();
        }
        if (shaderIndex == (int)FluidParticleShaderTypes::SpecimenShader)
        {
            ImGui::PushItemWidth(200);
            ImGui::ColorEdit3("Fluid Particle Color", glm::value_ptr(m_SceneData2D->PlainParticleColor), ImGuiColorEditFlags_PickerHueWheel);
            ImGui::ColorEdit3("Specimen Particle Color", glm::value_ptr(m_SceneData2D->SpecimenParticleColor), ImGuiColorEditFlags_PickerHueWheel);
            ImGui::Checkbox("Show Kernel Radius (=h)", &m_SceneData2D->ShowKernelRadius);
            ImGui::Checkbox("Highlight Neighbors (<h)", &m_SceneData2D->HighlightSpecimenNeighbors);

            if (m_SceneData2D->HighlightSpecimenNeighbors)
                ImGui::ColorEdit3("Highlight Color", glm::value_ptr(m_SceneData2D->SpecimenNeighborColor), ImGuiColorEditFlags_PickerHueWheel);

            ImGui::DragInt("Particle No.", &m_SceneData2D->SpecimenIndex, 1, 0, m_SceneData2D->PhysicsData2D->FluidData.size());
            ImGui::SameLine();
            if (ImGui::Button("Select Middle"))
                m_SceneData2D->SpecimenIndex = m_SceneData2D->PhysicsData2D->FluidData.size() / 2;

            ImGui::PopItemWidth();
        }
        if (shaderIndex == (int)FluidParticleShaderTypes::VelocityShader)
        {
            ImGui::DragFloat("Speed Max", &m_SceneData2D->VMax, 1, 20, 1000);
        }
        if (shaderIndex == (int)FluidParticleShaderTypes::SurfaceTensionShader)
        {
            ImGui::PushItemWidth(200);
            ImGui::ColorEdit3("Fluid Particle Color", glm::value_ptr(m_SceneData2D->PlainParticleColor), ImGuiColorEditFlags_PickerHueWheel);
            ImGui::ColorEdit3("Surface Particle Color", glm::value_ptr(m_SceneData2D->SurfaceParticleColor), ImGuiColorEditFlags_PickerHueWheel);
            ImGui::PopItemWidth();
        }
    }
    ImGui::PopItemWidth();
    ImGui::End();
}

void EditorLayer::DrawInspector2D()
{
    ImGui::Begin("Particle Inspector");

    FluidData2D& fluidData = m_SceneData2D->PhysicsData2D->FluidData;
    if (fluidData.empty()) {
        ImGui::TextDisabled("No particles");
        ImGui::End();
        return;
    }

    size_t specimenIndex = std::min((size_t)m_SceneData2D->SpecimenIndex, fluidData.size() - 1);

    ImGui::PushItemWidth(200);

    ImGui::DragInt("Particle No.", &m_SceneData2D->SpecimenIndex, 1, 0, m_SceneData2D->PhysicsData2D->FluidData.size() - 1);

    //kinematics
    ImGui::SeparatorText("Kinematics");
    ImGui::DragFloat2("Position", glm::value_ptr(fluidData.Positions[specimenIndex]), 1, 0.0f, 1000.0f);
    ImGui::BeginDisabled();
    ImGui::InputFloat2("Velocity", glm::value_ptr(fluidData.Velocities[specimenIndex]), "%.3f");
    ImGui::InputFloat2("Acceleration", glm::value_ptr(fluidData.Accelerations[specimenIndex]), "%.3f");
    ImGui::EndDisabled();

    //sph scalar quantities
    ImGui::SeparatorText("SPH Scalar Fields");
    ImGui::BeginDisabled();
    ImGui::InputFloat("Density", &fluidData.Densities[specimenIndex], 0.0f, 0.0f, "%.3f");
    ImGui::InputFloat("Pressure", &fluidData.Pressures[specimenIndex], 0.0f, 0.0f, "%.3f");
    ImGui::EndDisabled();

    //sph vector quantites
    ImGui::SeparatorText("SPH Vector Fields");
    ImGui::BeginDisabled();
    ImGui::InputFloat2("Pressure Force Density", glm::value_ptr(fluidData.PressureForceDensities[specimenIndex]), "%.3f");
    ImGui::InputFloat2("Viscous Force Density", glm::value_ptr(fluidData.ViscousForceDensities[specimenIndex]), "%.3f");
    ImGui::InputFloat2("Color Field Gradient", glm::value_ptr(fluidData.ColorFieldGradients[specimenIndex]), "%.3f");
    ImGui::EndDisabled();

    ImGui::PopItemWidth();
    ImGui::End();
}

void EditorLayer::DrawStats2D()
{
    ImGuiIO& io = ImGui::GetIO();
    const BoundingBox2D& viewport = m_SceneData2D->Viewport;

    int width, height;
    glfwGetWindowSize(Application::Get()->GetWindow()->Handle(), &width, &height);

    ImGui::Begin("Stats");
    ImGui::Text("%.1f FPS  |  %.3f ms/frame", io.Framerate, 1000.0f / io.Framerate);
    ImGui::Text("Particles: %d", (int)m_SceneData2D->PhysicsData2D->FluidData.size());
    ImGui::Text("Window: %d x %d  |  Viewport: %.0f x %.0f", width, height, viewport.width(), viewport.height());
    ImGui::End();
}

//3D

void EditorLayer::DrawControlsPanels3D()
{
    DrawSimulationControlsControlPanel3D();
    DrawVisualisationControlPanel3D();
}

void EditorLayer::DrawSimulationControlsControlPanel3D()
{
    ImGui::Begin("Simulation Controls");
    ImGui::TextDisabled("3D controls");
    ImGui::End();
}

void EditorLayer::DrawVisualisationControlPanel3D()
{
    ImGui::Begin("Visualisation Controls");
    ImGui::TextDisabled("3D visualisation");
    ImGui::End();
}

void EditorLayer::DrawInspector3D()
{
    ImGui::Begin("Particle Inspector");
    ImGui::TextDisabled("3D inspector");
    ImGui::End();
}

void EditorLayer::DrawStats3D()
{
    ImGuiIO& io = ImGui::GetIO();
    const BoundingBox2D& viewport = m_SceneData3D->Viewport;

    int width, height;
    glfwGetWindowSize(Application::Get()->GetWindow()->Handle(), &width, &height);

    ImGui::Begin("Stats");
    ImGui::Text("%.1f FPS  |  %.3f ms/frame", io.Framerate, 1000.0f / io.Framerate);
    ImGui::Text("Window: %d x %d  |  Viewport: %.0f x %.0f", width, height, viewport.width(), viewport.height());
    ImGui::End();
}


void EditorLayer::BeginFrame()
{
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
}

void EditorLayer::EndFrame()
{
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

void EditorLayer::Destroy()
{
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
}
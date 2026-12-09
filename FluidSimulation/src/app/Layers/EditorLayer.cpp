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
    ImGui::PushItemWidth(100);

    PhysicsData3D& state = *m_SceneData3D->PhysicsData3D;
    FluidParameters3D& fluidParameters = state.FluidParameters;

    //scene setup: initial particle layout
    if (ImGui::CollapsingHeader("Setup", ImGuiTreeNodeFlags_DefaultOpen))
    {
        bool a = ImGui::DragInt("Count", &fluidParameters.FluidParticleCount, 10.0f, 1, 2000000);

        if (ImGui::Button("Set") || (a && !fluidParameters.SimulationRunning))
        {
            state.OrganiseFluidParticles(fluidParameters.FluidParticleCount, fluidParameters.ParticleSpacing);
        }
    }

    //fluid's physical parameters (SI units)
    if (ImGui::CollapsingHeader("Fluid (SPH)", ImGuiTreeNodeFlags_DefaultOpen))
    {
        ImGui::SeparatorText("Influences");
        ImGui::Checkbox("Influenced by Gravity", &fluidParameters.InfluencedByGravity);
        ImGui::Checkbox("Influenced by Pressure", &fluidParameters.InfluencedByPressure);
        ImGui::Checkbox("Influenced by Surface Tension", &fluidParameters.InfluencedBySurfaceTension);
        ImGui::Checkbox("Influenced by Boundary Particles", &fluidParameters.InfluencedByBoundaryParticles);
        ImGui::Checkbox("Influenced by Viscous Force", &fluidParameters.InfluencedByViscousForce);

        ImGui::SeparatorText("Coefficients");
        ImGui::DragFloat("Stiffness (k)", &fluidParameters.Stiffness, 0.1f, 0.0f, 1000.0f, "%.1f");
        ImGui::DragFloat("Viscosity (v)", &fluidParameters.Viscosity, 0.01f, 0.0f, 100.0f, "%.3f");
        ImGui::DragFloat("Tension (o)", &fluidParameters.TensionCoefficient, 0.001f, 0.0f, 10.0f, "%.4f");

        ImGui::SeparatorText("Other ");
        bool changedRestDensity = ImGui::DragFloat("Rest Density (p0)", &fluidParameters.RestDensity, 1.0f, 100.0f, 5000.0f, "%.0f");
        bool changedSpacing = ImGui::DragFloat("Particle Spacing (d)", &fluidParameters.ParticleSpacing, 0.0005f, 0.005f, 0.2f, "%.4f");
        ImGui::DragFloat("Surface Tension Threshold (l)", &fluidParameters.SurfaceTensionThreshold, 0.1f, 0.0f, 1000.0f, "%.2f");
        ImGui::Checkbox("Clamp Pressure (>0)", &fluidParameters.ClampPressure);

        if (changedSpacing || changedRestDensity)
        {
            float d = fluidParameters.ParticleSpacing;

            fluidParameters.ParticleMass = fluidParameters.RestDensity * d * d * d;
            fluidParameters.SmoothingRadius = 2.50f * d;
            fluidParameters.SurfaceTensionThreshold = 0.75f / fluidParameters.SmoothingRadius;

            state.OrganiseBoundaryParticles();

            if (!fluidParameters.SimulationRunning)
                state.OrganiseFluidParticles(fluidParameters.FluidParticleCount, d);
        }

        ImGui::SeparatorText("Derived");
        ImGui::BeginDisabled();
        ImGui::DragFloat("Particle Mass (m)", &fluidParameters.ParticleMass, 1, 0, 0, "%.6f");
        ImGui::DragFloat("Smoothing Radius (h)", &fluidParameters.SmoothingRadius, 1, 0, 0, "%.4f");
        ImGui::DragFloat("Gamma Correction 1 (γ1)", &fluidParameters.Gamma1);
        ImGui::DragFloat("Gamma Correction 2 (γ2)", &fluidParameters.Gamma2);
        ImGui::EndDisabled();
    }

    if (ImGui::CollapsingHeader("Boundary", ImGuiTreeNodeFlags_DefaultOpen))
    {
        BoundingBox3D& domain = state.BoundaryParameters.ParticleDomain;

        glm::vec3 domainMin = domain.min();
        glm::vec3 domainMax = domain.max();

        ImGui::PushItemWidth(200);
        bool changedMin = ImGui::DragFloat3("Min (m)", glm::value_ptr(domainMin), 0.01f, -10.0f, 10.0f, "%.2f");
        bool changedMax = ImGui::DragFloat3("Max (m)", glm::value_ptr(domainMax), 0.01f, -10.0f, 10.0f, "%.2f");
        ImGui::PopItemWidth();

        if (ImGui::Button("Reset to 1 m Cube"))
        {
            domainMin = glm::vec3(0.0f);
            domainMax = glm::vec3(1.0f);
            changedMin = changedMax = true;
        }

        if (changedMin || changedMax)
        {
            //this keeps the box at least one smoothing radius wide on every axis
            float minimumSize = fluidParameters.SmoothingRadius;
            domainMax = glm::max(domainMax, domainMin + glm::vec3(minimumSize));

            domain.SetMin(domainMin);
            domain.SetMax(domainMax);

            state.OrganiseBoundaryParticles();

            if (!fluidParameters.SimulationRunning)
                state.OrganiseFluidParticles(fluidParameters.FluidParticleCount, fluidParameters.ParticleSpacing);
        }

        glm::vec3 size = domain.size();
        ImGui::BeginDisabled();
        ImGui::Text("Size: %.2f x %.2f x %.2f m", size.x, size.y, size.z);
        ImGui::EndDisabled();
    }

    //simulation
    if (ImGui::CollapsingHeader("State", ImGuiTreeNodeFlags_DefaultOpen))
    {
        if (ImGui::Button(fluidParameters.SimulationRunning ? "Pause Simulation" : "Begin Simulation"))
        {
            fluidParameters.SimulationRunning = !fluidParameters.SimulationRunning;
        }
    }

    ImGui::PopItemWidth();
    ImGui::End();
}

void EditorLayer::DrawVisualisationControlPanel3D()
{
    //visualisation... no effect on physics
    ImGui::Begin("Visualisation Controls");
    ImGui::PushItemWidth(100);
    if (ImGui::CollapsingHeader("Visualisation", ImGuiTreeNodeFlags_DefaultOpen))
    {
        ImGui::SeparatorText("Fluid Particles");
        ImGui::DragFloat("Fluid Particle Radius", &PhysicsSolver3D::FluidParticleRadius, 0.0005f, 0.001f, 0.1f, "%.4f");

        ImGui::SeparatorText("Boundary");
        ImGui::Checkbox("Show Boundary", &m_SceneData3D->ShowParticleDomain);
        ImGui::Checkbox("Show Boundary Particles", &m_SceneData3D->ShowBoundaryParticles);
        if (m_SceneData3D->ShowBoundaryParticles)
            ImGui::DragFloat("Boundary Particle Radius", &PhysicsSolver3D::BoundaryParticleRadius, 0.0005f, 0.001f, 0.1f, "%.4f");

        ImGui::SeparatorText("Shading");
        static const char* particleShaderNames[] = { "Plain Shader", "Specimen Shader", "Velocity Shader", "Surface Tension Shader" };

        ImGui::PushItemWidth(200);
        int shaderIndex = (int)m_SceneData3D->FluidParticleShader;
        if (ImGui::Combo("Fluid Shader", &shaderIndex, particleShaderNames, IM_ARRAYSIZE(particleShaderNames)))
            m_SceneData3D->FluidParticleShader = (FluidParticleShaderTypes)shaderIndex;
        ImGui::PopItemWidth();

        if (shaderIndex == (int)FluidParticleShaderTypes::PlainShader)
        {
            ImGui::PushItemWidth(200);
            ImGui::ColorEdit3("Fluid Particle Color", glm::value_ptr(m_SceneData3D->PlainParticleColor), ImGuiColorEditFlags_PickerHueWheel);
            ImGui::PopItemWidth();
        }
        if (shaderIndex == (int)FluidParticleShaderTypes::SpecimenShader)
        {
            ImGui::PushItemWidth(200);
            ImGui::ColorEdit3("Fluid Particle Color", glm::value_ptr(m_SceneData3D->PlainParticleColor), ImGuiColorEditFlags_PickerHueWheel);
            ImGui::ColorEdit3("Specimen Particle Color", glm::value_ptr(m_SceneData3D->SpecimenParticleColor), ImGuiColorEditFlags_PickerHueWheel);
            ImGui::Checkbox("Show Kernel Radius (=h)", &m_SceneData3D->ShowKernelRadius);
            ImGui::Checkbox("Highlight Neighbors (<h)", &m_SceneData3D->HighlightSpecimenNeighbors);

            if (m_SceneData3D->HighlightSpecimenNeighbors)
                ImGui::ColorEdit3("Highlight Color", glm::value_ptr(m_SceneData3D->SpecimenNeighborColor), ImGuiColorEditFlags_PickerHueWheel);

            int maxIndex = std::max(0, (int)m_SceneData3D->PhysicsData3D->FluidData.size() - 1);
            ImGui::DragInt("Particle No.", &m_SceneData3D->SpecimenIndex, 1, 0, maxIndex);
            ImGui::SameLine();
            if (ImGui::Button("Select Middle"))
                m_SceneData3D->SpecimenIndex = m_SceneData3D->PhysicsData3D->FluidData.size() / 2;

            ImGui::PopItemWidth();
        }
        if (shaderIndex == (int)FluidParticleShaderTypes::VelocityShader)
        {
            ImGui::DragFloat("Speed Max", &m_SceneData3D->VMax, 0.05f, 0.1f, 20.0f, "%.2f");
        }
        if (shaderIndex == (int)FluidParticleShaderTypes::SurfaceTensionShader)
        {
            ImGui::PushItemWidth(200);
            ImGui::ColorEdit3("Fluid Particle Color", glm::value_ptr(m_SceneData3D->PlainParticleColor), ImGuiColorEditFlags_PickerHueWheel);
            ImGui::ColorEdit3("Surface Particle Color", glm::value_ptr(m_SceneData3D->SurfaceParticleColor), ImGuiColorEditFlags_PickerHueWheel);
            ImGui::PopItemWidth();
        }
    }
    ImGui::PopItemWidth();
    ImGui::End();
}

void EditorLayer::DrawInspector3D()
{
    ImGui::Begin("Particle Inspector");

    PhysicsData3D& state = *m_SceneData3D->PhysicsData3D;
    size_t count = state.FluidData.size();

    if (count == 0) {
        ImGui::TextDisabled("No particles");
        ImGui::End();
        return;
    }

    ImGui::PushItemWidth(200);
    ImGui::DragInt("Particle No.", &m_SceneData3D->SpecimenIndex, 1, 0, (int)count - 1);
    size_t specimenIndex = std::min((size_t)m_SceneData3D->SpecimenIndex, count - 1);

    //the simulation lives on the GPU, so read back just this one particle
    const GPUSSBOIDs& ids = state.GPUSSBOIds;
    GLintptr vectorOffset = (GLintptr)(specimenIndex * sizeof(glm::vec4));
    GLintptr scalarOffset = (GLintptr)(specimenIndex * sizeof(float));

    glm::vec4 position{}, velocity{}, acceleration{}, pressureForce{}, viscousForce{}, colorFieldGradient{};
    float density = 0.0f, pressure = 0.0f;

    glGetNamedBufferSubData(ids.PositionsID, vectorOffset, sizeof(glm::vec4), &position);
    glGetNamedBufferSubData(ids.VelocitiesID, vectorOffset, sizeof(glm::vec4), &velocity);
    glGetNamedBufferSubData(ids.AccelerationsID, vectorOffset, sizeof(glm::vec4), &acceleration);
    glGetNamedBufferSubData(ids.PressureForceDensitiesID, vectorOffset, sizeof(glm::vec4), &pressureForce);
    glGetNamedBufferSubData(ids.ViscousForceDensitiesID, vectorOffset, sizeof(glm::vec4), &viscousForce);
    glGetNamedBufferSubData(ids.ColorFieldGradientsID, vectorOffset, sizeof(glm::vec4), &colorFieldGradient);
    glGetNamedBufferSubData(ids.DensitiesID, scalarOffset, sizeof(float), &density);
    glGetNamedBufferSubData(ids.PressuresID, scalarOffset, sizeof(float), &pressure);

    ImGui::BeginDisabled();

    //kinematics
    ImGui::SeparatorText("Kinematics");
    ImGui::InputFloat3("Position", glm::value_ptr(position), "%.4f");
    ImGui::InputFloat3("Velocity", glm::value_ptr(velocity), "%.3f");
    ImGui::InputFloat3("Acceleration", glm::value_ptr(acceleration), "%.3f");

    //sph scalar quantities
    ImGui::SeparatorText("SPH Scalar Fields");
    ImGui::InputFloat("Density", &density, 0.0f, 0.0f, "%.3f");
    ImGui::InputFloat("Pressure", &pressure, 0.0f, 0.0f, "%.3f");

    //sph vector quantites
    ImGui::SeparatorText("SPH Vector Fields");
    ImGui::InputFloat3("Pressure Force Density", glm::value_ptr(pressureForce), "%.3f");
    ImGui::InputFloat3("Viscous Force Density", glm::value_ptr(viscousForce), "%.3f");
    ImGui::InputFloat3("Color Field Gradient", glm::value_ptr(colorFieldGradient), "%.3f");

    ImGui::EndDisabled();

    ImGui::PopItemWidth();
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
    ImGui::Text("Particles: %d  |  Boundary: %d", (int)m_SceneData3D->PhysicsData3D->FluidData.size(), (int)m_SceneData3D->PhysicsData3D->BoundaryData.size());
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
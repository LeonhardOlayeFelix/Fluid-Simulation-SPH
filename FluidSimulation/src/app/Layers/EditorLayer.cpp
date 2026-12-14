#include "EditorLayer.h"
#include "../Application.h"
#include "../../vendor/imgui/imgui.h"
#include "../../vendor/imgui/imgui_impl_glfw.h"
#include "../../vendor/imgui/imgui_impl_opengl3.h"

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
    DrawControlsPanels3D();
    DrawStats3D();
    DrawInspector3D();

    EndFrame();
}

void EditorLayer::DrawViewport()
{
    ImGui::Begin("Viewport");

    auto oldSize = m_SceneData3D->Viewport.size();
    auto currSize = ImGui::GetContentRegionAvail();
    if (currSize.x != oldSize.x || currSize.y != oldSize.y) 
    {
        m_SceneData3D->ContentRegionAvailValue = glm::vec2{ currSize.x, currSize.y };
        m_SceneData3D->ImGuiViewportSizeChanged = true;
    }

    ImGui::Image(reinterpret_cast<void*>((intptr_t)m_SceneData3D->FramebufferTextureId), currSize, ImVec2(0, 1), ImVec2(1, 0));

    ImGui::End();
}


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
        static const char* particleShaderNames[] = { "Plain Shader", "Specimen Shader", "Velocity Shader", "Surface Tension Shader", "Density Shader"};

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
        if (shaderIndex == (int)FluidParticleShaderTypes::DensityShader) {
            ImGui::PushItemWidth(200);
            ImGui::ColorEdit3("Fluid Particle Color", glm::value_ptr(m_SceneData3D->PlainParticleColor), ImGuiColorEditFlags_PickerHueWheel);
            ImGui::DragFloat("Max Density Deviation (%)", &m_SceneData3D->MaxDensityDeviation, 0.01f, 0.1f, 1.0f, "%.2f");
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
    ImGui::Checkbox("Enabled", &m_SceneData3D->ParticleInspectorEnabled);
    ImGui::SameLine();
    ImGui::TextColored(ImVec4(1.0f, 0.35f, 0.35f, 1.0f), "(Has significant performance impact)");
    bool specimenIndexChanged = ImGui::DragInt("Particle No.", &m_SceneData3D->SpecimenIndex, 1, 0, (int)count - 1);

    if (m_SceneData3D->ParticleInspectorEnabled && (shouldRefresh() || specimenIndexChanged))
    {
        refreshParticleInspectorSnapshot();
    }

    ImGui::BeginDisabled();

    //kinematics
    ImGui::SeparatorText("Kinematics");
    ImGui::Text("Position:      %.4f  %.4f  %.4f", m_Snapshot.position.x, m_Snapshot.position.y, m_Snapshot.position.z);
    ImGui::Text("Velocity:      %.3f  %.3f  %.3f", m_Snapshot.velocity.x, m_Snapshot.velocity.y, m_Snapshot.velocity.z);
    ImGui::Text("Acceleration:  %.3f  %.3f  %.3f", m_Snapshot.acceleration.x, m_Snapshot.acceleration.y, m_Snapshot.acceleration.z);

    //sph scalar quantities
    ImGui::SeparatorText("SPH Scalar Fields");
    ImGui::Text("Density:   %.3f", m_Snapshot.density);
    ImGui::Text("Pressure:  %.3f", m_Snapshot.pressure);

    //sph vector quantites
    ImGui::SeparatorText("SPH Vector Fields");
    ImGui::Text("Pressure Force:  %.3f  %.3f  %.3f", m_Snapshot.pressureForce.x, m_Snapshot.pressureForce.y, m_Snapshot.pressureForce.z);
    ImGui::Text("Viscous Force:   %.3f  %.3f  %.3f", m_Snapshot.viscousForce.x, m_Snapshot.viscousForce.y, m_Snapshot.viscousForce.z);
    ImGui::Text("Color Field Gradient:    %.3f  %.3f  %.3f", m_Snapshot.colorFieldGradient.x, m_Snapshot.colorFieldGradient.y, m_Snapshot.colorFieldGradient.z);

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
    double minFrequency = 1.0, maxFrequency = 60.0;
    ImGui::PushItemWidth(200);
    ImGui::SliderScalar("Refresh Rate", ImGuiDataType_Double, &m_GPUSnapshotRefreshFrequency, &minFrequency, &maxFrequency, "%.0f Hz");
    ImGui::PopItemWidth();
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

bool EditorLayer::shouldRefresh()
{
    double currentTime = glfwGetTime();
    if (currentTime - m_LastRefreshTime >= 1 / m_GPUSnapshotRefreshFrequency) {
        m_LastRefreshTime = currentTime;
        return true;
    }
    return false;
}

void EditorLayer::refreshParticleInspectorSnapshot()
{
    PhysicsData3D& state = *m_SceneData3D->PhysicsData3D;
    size_t count = state.FluidData.size();

    size_t specimenIndex = std::min((size_t)m_SceneData3D->SpecimenIndex, count - 1);

    GLintptr vectorOffset = (GLintptr)(specimenIndex * sizeof(glm::vec4));
    GLintptr scalarOffset = (GLintptr)(specimenIndex * sizeof(float));

    if (m_SceneData3D->ParticleInspectorEnabled)
    {
        const GPUSSBOIDs& ids = state.GPUSSBOIds;
        glGetNamedBufferSubData(ids.PositionsID, vectorOffset, sizeof(glm::vec4), &m_Snapshot.position);
        glGetNamedBufferSubData(ids.VelocitiesID, vectorOffset, sizeof(glm::vec4), &m_Snapshot.velocity);
        glGetNamedBufferSubData(ids.AccelerationsID, vectorOffset, sizeof(glm::vec4), &m_Snapshot.acceleration);
        glGetNamedBufferSubData(ids.PressureForceDensitiesID, vectorOffset, sizeof(glm::vec4), &m_Snapshot.pressureForce);
        glGetNamedBufferSubData(ids.ViscousForceDensitiesID, vectorOffset, sizeof(glm::vec4), &m_Snapshot.viscousForce);
        glGetNamedBufferSubData(ids.ColorFieldGradientsID, vectorOffset, sizeof(glm::vec4), &m_Snapshot.colorFieldGradient);
        glGetNamedBufferSubData(ids.DensitiesID, scalarOffset, sizeof(float), &m_Snapshot.density);
        glGetNamedBufferSubData(ids.PressuresID, scalarOffset, sizeof(float), &m_Snapshot.pressure);
    }

    m_Snapshot.pressureForce /= m_Snapshot.density;
    m_Snapshot.viscousForce /= m_Snapshot.density;
}

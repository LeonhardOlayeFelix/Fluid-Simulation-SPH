#include <random>

#include "RenderLayer2D.h"
#include "../../Physics/2D/PhysicsSolver2D.h"

RenderLayer2D::RenderLayer2D(std::shared_ptr<SceneData2D> sceneData) : m_SceneData(sceneData)
{
    Primitive circlePrimitive = Primitives::Circle(16);
    Primitive squarePrimitive = Primitives::NDCQuad();

    m_CircleVbo = VertexBuffer(circlePrimitive);
    m_CircleIbo = IndexBuffer(circlePrimitive);
    m_CircleVao.RecordVBOLayout(m_CircleVbo, { 3 });
    m_CircleVao.RecordIndexBuffer(m_CircleIbo);

    m_BoundaryCircleVbo = VertexBuffer(circlePrimitive);
    m_BoundaryCircleIbo = IndexBuffer(circlePrimitive);
    m_BoundaryCircleVao.RecordVBOLayout(m_BoundaryCircleVbo, { 3 });
    m_BoundaryCircleVao.RecordIndexBuffer(m_BoundaryCircleIbo);

    m_QuadVbo = VertexBuffer(squarePrimitive);
    m_QuadIbo = IndexBuffer(squarePrimitive);
    m_QuadVao.RecordVBOLayout(m_QuadVbo, {3, 2});
    m_QuadVao.RecordIndexBuffer(m_QuadIbo);

    m_ArrowVbo = VertexBuffer(squarePrimitive);
    m_ArrowIbo = IndexBuffer(squarePrimitive);
    m_ArrowVao.RecordVBOLayout(m_ArrowVbo, { 3, 2 });
    m_ArrowVao.RecordIndexBuffer(m_ArrowIbo);

    m_PlainParticleShader =     ShaderProgram("resources/shaders/2D/PlainParticleShader.shader");
    m_SpecimenParticleShader =  ShaderProgram("resources/shaders/2D/SpecimenParticleShader.shader");
    m_VelocityParticleShader =  ShaderProgram("resources/shaders/2D/VelocityParticleShader.shader");
    m_SurfaceParticleShader =   ShaderProgram("resources/shaders/2D/SurfaceTensionParticleShader.shader");
    m_BoundaryParticleShader =  ShaderProgram("resources/shaders/2D/BoundaryParticleShader.shader");

    m_KernelRadiusFallOffShader =   ShaderProgram("resources/shaders/2D/KernelRadiusFallOffShader.shader");
    m_KernelRadiusOutlineShader =   ShaderProgram("resources/shaders/2D/KernelRadiusOutlineShader.shader");
    m_BoundingBoxOutlineShader =    ShaderProgram("resources/shaders/2D/BoundingBoxOutlineShader.shader");
    m_ArrowShader = ShaderProgram("resources/shaders/2D/ArrowShader.shader");

    m_TestingShader = ShaderProgram("resources/shaders/2D/TestingShader.shader");
    m_ComputeShader = ShaderProgram("resources/shaders/2D/ComputeShader.shader");

    m_MatricesUbo = UniformBuffer(sizeof(glm::mat4));
    m_MatricesUbo.BindToPoint(0);

    BoundingBox2D Viewport = m_SceneData->Viewport;

    m_RenderFbo = FrameBuffer(Viewport.width(), Viewport.height(), 6);
    m_RenderFbo.AddAttachment(AttachmentTarget::Color, AttachmentStorage::Texture);
    m_RenderFbo.AddAttachment(AttachmentTarget::DepthStencil, AttachmentStorage::RenderBuffer);

    m_RenderFbo2 = FrameBuffer(Viewport.width(), Viewport.height(), 6);
    m_RenderFbo2.AddAttachment(AttachmentTarget::Color, AttachmentStorage::Texture);
    m_RenderFbo2.AddAttachment(AttachmentTarget::DepthStencil, AttachmentStorage::RenderBuffer);

    m_ResolveFbo = FrameBuffer(Viewport.width(), Viewport.height());
    m_ResolveFbo.AddAttachment(AttachmentTarget::Color, AttachmentStorage::Texture);

    m_ResolveFbo2 = FrameBuffer(Viewport.width(), Viewport.height());
    m_ResolveFbo2.AddAttachment(AttachmentTarget::Color, AttachmentStorage::Texture);

}

RenderLayer2D::~RenderLayer2D()
{

}

void RenderLayer2D::OnUpdate(double ts)
{
    if (m_SceneData->ImGuiViewportSizeChanged)
        OnGuiViewportSizeChanged();
}

void RenderLayer2D::OnRender()
{
    BeginFrame();

    ReadSceneData();

    BindGPUBuffers();

    FluidData2D& fluidData = m_SceneData->PhysicsData->FluidData;
    BoundaryData2D& boundaryData = m_SceneData->PhysicsData->BoundaryData;

    if (!fluidData.empty())
    {

        if (m_SceneData->ShowKernelRadius && m_SceneData->FluidParticleShader == FluidParticleShaderTypes::SpecimenShader)
            DrawKernelRadiusFallOff(m_SceneData->SpecimenIndex);

        DrawFluidParticles();

        if (m_SceneData->ShowKernelRadius && m_SceneData->FluidParticleShader == FluidParticleShaderTypes::SpecimenShader)
            DrawKernelRadiusOutline(m_SceneData->SpecimenIndex);

        if (m_SceneData->ShowForceArrow)
            DrawForceArrows();
    }

    if (m_SceneData->ShowParticleDomain) 
    {
        DrawBoundingBox(m_SceneData->PhysicsData->BoundaryParameters.ParticleDomain);
    }

    if (m_SceneData->ShowBoundaryParticles) 
    {
        DrawBoundaryParticles(boundaryData);
    }

    EndFrame();

    m_RenderFbo2.Bind();
    RenderCommand::Clear();

    /*m_ComputeShader.SetUniform1f("u_Time", glfwGetTime());
    m_ComputeShader.DispatchCompute(m_Texture1.GetWidth(), m_Texture1.GetHeight(), 1);

    RenderCommand::PlaceMemoryBarrier(GL_ALL_BARRIER_BITS);

    m_TestingShader.SetUniformMat4f("u_Model", m_SceneData->Viewport.GetCopyScaledAboutCentre(0.6).ndcTransform());
    m_TestingShader.SetUniform1i("u_Tex", 0);
    RenderCommand::DrawElements(m_QuadVao, m_TestingShader);*/

    m_RenderFbo2.Blit(m_ResolveFbo2);
    m_RenderFbo2.Unbind();

    WriteSceneData();

}

void RenderLayer2D::DrawKernelRadiusFallOff(int specimenIndex)
{
    m_KernelRadiusFallOffShader.SetUniform1i("u_SpecimenIndex", specimenIndex);
    m_KernelRadiusFallOffShader.SetUniform1i("u_H", m_SceneData->PhysicsData->FluidParameters.SmoothingRadius);

    RenderCommand::DrawElements(m_QuadVao, m_KernelRadiusFallOffShader);
}

void RenderLayer2D::DrawKernelRadiusOutline(int specimenIndex)
{
    m_KernelRadiusOutlineShader.SetUniform1i("u_SpecimenIndex", specimenIndex);
    m_KernelRadiusOutlineShader.SetUniform1i("u_H", m_SceneData->PhysicsData->FluidParameters.SmoothingRadius);

    RenderCommand::DrawElements(m_QuadVao, m_KernelRadiusOutlineShader);
}

void RenderLayer2D::DrawBoundingBox(BoundingBox2D box)
{
    glm::vec2 scale = box.ndcScaleFactor();
    glm::vec2 trans = box.ndcTranslation();

    glm::mat4 model = glm::scale(glm::translate(glm::mat4(1.0f), { trans.x, trans.y, 0 }), { scale.x, scale.y, 1.0f });
    m_BoundingBoxOutlineShader.SetUniformMat4f("u_Model", model);

    RenderCommand::DrawElements(m_QuadVao, m_BoundingBoxOutlineShader);

}

void RenderLayer2D::DrawForceArrows()
{
    const FluidData2D& fluidData = m_SceneData->PhysicsData->FluidData;

    m_ArrowShader.SetUniform1f("u_ArrowLengthMax", m_SceneData->ArrowLengthMax);
    m_ArrowShader.SetUniform1f("u_ArrowWidth", m_SceneData->ArrowWidth);
    m_ArrowShader.SetUniform1i("u_NegateDirection", m_SceneData->FlipForceArrow);
    
    RenderCommand::DrawElementsInstanced(m_ArrowVao, m_ArrowShader, fluidData.size());
}

void RenderLayer2D::DrawFluidParticles()
{
    const FluidData2D& fluidData = m_SceneData->PhysicsData->FluidData;

    ShaderProgram& shader = selectFluidParticleShader();

    setFluidParticleShaderUniforms(shader);

    RenderCommand::DrawElementsInstanced(m_CircleVao, shader, fluidData.size());
}

void RenderLayer2D::DrawBoundaryParticles(const BoundaryData2D& boundaryParticles)
{
    m_BoundaryParticleShader.SetUniform1f("u_BallRadius", PhysicsSolver2D::BoundaryParticleRadius);

    RenderCommand::DrawElementsInstanced(m_BoundaryCircleVao, m_BoundaryParticleShader, boundaryParticles.size());

}

void RenderLayer2D::BeginFrame()
{
    m_RenderFbo.Bind();
    RenderCommand::Clear();
}

void RenderLayer2D::EndFrame()
{
    m_RenderFbo.Blit(m_ResolveFbo);
    m_RenderFbo.Unbind();
}

void RenderLayer2D::WriteSceneData()
{
    m_SceneData->FramebufferTextureId = m_ResolveFbo.GetColorTexture().GetId();
    m_SceneData->FramebufferTextureId2 = m_ResolveFbo2.GetColorTexture().GetId();

}

void RenderLayer2D::ReadSceneData()
{

}

void RenderLayer2D::BindGPUBuffers()
{
    const GPUSSBOIDs& ids = m_SceneData->PhysicsData->GPUSSBOIds;

    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, SSBOBinding::Positions, ids.PositionsID);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, SSBOBinding::PredictedPositions, ids.PredictedPositionsID);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, SSBOBinding::Velocities, ids.VelocitiesID);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, SSBOBinding::PredictedVelocities, ids.PredictedVelocitiesID);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, SSBOBinding::Accelerations, ids.AccelerationsID);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, SSBOBinding::PressureForceDensities, ids.PressureForceDensitiesID);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, SSBOBinding::ViscousForceDensities, ids.ViscousForceDensitiesID);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, SSBOBinding::SurfaceTensionForceDensities, ids.SurfaceTensionForceDensitiesID);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, SSBOBinding::ColorFieldGradients, ids.ColorFieldGradientsID);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, SSBOBinding::ResultantForceDensities, ids.ResultantForceDensitiesID);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, SSBOBinding::Densities, ids.DensitiesID);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, SSBOBinding::Pressures, ids.PressuresID);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, SSBOBinding::BoundaryPositions, ids.BoundaryPositionsID);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, SSBOBinding::Statistics, ids.StatisticsID);
}

ShaderProgram& RenderLayer2D::selectFluidParticleShader()
{

    if (m_SceneData->FluidParticleShader == FluidParticleShaderTypes::PlainShader)
        return m_PlainParticleShader;
    if (m_SceneData->FluidParticleShader == FluidParticleShaderTypes::SpecimenShader)
        return m_SpecimenParticleShader;
    if (m_SceneData->FluidParticleShader == FluidParticleShaderTypes::VelocityShader)
        return m_VelocityParticleShader;
    if (m_SceneData->FluidParticleShader == FluidParticleShaderTypes::SurfaceTensionShader)
        return m_SurfaceParticleShader;

    return m_PlainParticleShader;
}

void RenderLayer2D::setFluidParticleShaderUniforms(ShaderProgram& shader)
{
    const FluidParameters2D& fluidParameters = m_SceneData->PhysicsData->FluidParameters;
    const FluidData2D& fluidData = m_SceneData->PhysicsData->FluidData;
    const float ballRadius = m_SceneData->MatchBallSizeToSpacing ? fluidParameters.ParticleSpacing / 2 : PhysicsSolver2D::FluidParticleRadius;
    size_t specimenIndex = std::min((size_t)m_SceneData->SpecimenIndex, fluidData.size() - 1);

    if (m_SceneData->FluidParticleShader == FluidParticleShaderTypes::PlainShader)
    {
        shader.SetUniform3f("u_ParticleColor", m_SceneData->PlainParticleColor);
        shader.SetUniform1f("u_BallRadius", (m_SceneData->MatchBallSizeToSpacing ? fluidParameters.ParticleSpacing / 2 : PhysicsSolver2D::FluidParticleRadius));
    }
    if (m_SceneData->FluidParticleShader == FluidParticleShaderTypes::SpecimenShader)
    {
        shader.SetUniform1i("u_SpecimenIndex", specimenIndex);
        shader.SetUniform1i("u_HighlightNeighbors", m_SceneData->HighlightSpecimenNeighbors);

        shader.SetUniform3f("u_ParticleColor", m_SceneData->PlainParticleColor);
        shader.SetUniform3f("u_SpecimenColor", m_SceneData->SpecimenParticleColor);
        shader.SetUniform3f("u_NeighborColor", m_SceneData->SpecimenNeighborColor);

        shader.SetUniform1f("u_SmoothingRadiusSquared", fluidParameters.SmoothingRadius * fluidParameters.SmoothingRadius);
        shader.SetUniform1f("u_SpecimenBallRadius", fluidParameters.ParticleSpacing / 2);
    }
    if (m_SceneData->FluidParticleShader == FluidParticleShaderTypes::VelocityShader)
    {
        shader.SetUniform1f("u_MaxVelocitySize", m_SceneData->VMax);
    }
    if (m_SceneData->FluidParticleShader == FluidParticleShaderTypes::SurfaceTensionShader)
    {
        shader.SetUniform3f("u_ParticleColor", m_SceneData->PlainParticleColor);
        shader.SetUniform3f("u_SurfaceParticleColor", m_SceneData->SurfaceParticleColor);
        shader.SetUniform1f("u_SurfaceTensionThreshold", fluidParameters.SurfaceTensionThreshold);
    }

    shader.SetUniform1f("u_BallRadius", ballRadius);
}

float RenderLayer2D::getAspectRatio()
{
    BoundingBox2D viewport = m_SceneData->Viewport;

    return viewport.width() / viewport.height();
}

void RenderLayer2D::OnGuiViewportSizeChanged()
{
    int width = m_SceneData->ContentRegionAvailValue.x;
    int height = m_SceneData->ContentRegionAvailValue.y;

    PhysicsData2D& state = *m_SceneData->PhysicsData;

    float d = state.FluidParameters.ParticleSpacing;

    BoundingBox2D& viewportDomain = m_SceneData->Viewport;
    BoundingBox2D& particleDomain = state.BoundaryParameters.ParticleDomain;

    viewportDomain = BoundingBox2D({0, 0}, {width, height});
    particleDomain = viewportDomain.getInset(2 * d);


    glViewport(0, 0, width, height);
    m_RenderFbo.Resize(width, height);
    m_RenderFbo2.Resize(width, height);
    m_ResolveFbo.Resize(width, height);
    m_ResolveFbo2.Resize(width, height);

    glm::mat4 newProjectionMatrix = glm::ortho(viewportDomain.xmin(), viewportDomain.xmax(), viewportDomain.ymin(), viewportDomain.ymax(), -1.0f, 1.0f);
    m_MatricesUbo.SetData(glm::value_ptr(newProjectionMatrix), sizeof(glm::mat4), 0);

    if (!state.FluidParameters.SimulationRunning && m_SceneData->InGridFormation)
        m_SceneData->PhysicsData->OrganiseFluidParticles(state.FluidParameters.FluidParticleCount, d);

    m_SceneData->PhysicsData->OrganiseBoundaryParticles();

    OnRender();
    m_SceneData->ImGuiViewportSizeChanged = false;
}


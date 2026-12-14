#include "RenderLayer3D.h"
#include "../Application.h"
#include "../Physics/PhysicsSolver3D.h"

RenderLayer3D::RenderLayer3D(std::shared_ptr<SceneData3D> sceneData) : m_SceneData(sceneData)
{
	Primitive squarePrimitive = Primitives::NDCQuad();

	m_DirectionalLight = DirectionalLight(glm::vec3(0.25f), glm::vec3(0.75f), glm::vec3(0.25f), glm::vec3(0.0f, -1.0f, 0.0f));


	m_QuadVbo = VertexBuffer(squarePrimitive);
	m_QuadIbo = IndexBuffer(squarePrimitive);
	m_QuadVao.RecordVBOLayout(m_QuadVbo, { 3, 2 });
	m_QuadVao.RecordIndexBuffer(m_QuadIbo);

	glCreateVertexArrays(1, &m_EmptyVao);

	m_PlainParticleShader = ShaderProgram("resources/shaders/3D/PlainParticleShader.shader");
	m_SpecimenParticleShader = ShaderProgram("resources/shaders/3D/SpecimenParticleShader.shader");
	m_VelocityParticleShader = ShaderProgram("resources/shaders/3D/VelocityParticleShader.shader");
	m_SurfaceParticleShader = ShaderProgram("resources/shaders/3D/SurfaceTensionParticleShader.shader");
	m_DensityParticleShader = ShaderProgram("resources/shaders/3D/DensityParticleShader.shader");
	m_BoundaryParticleShader = ShaderProgram("resources/shaders/3D/BoundaryParticleShader.shader");
	m_BoundingBoxOutlineShader = ShaderProgram("resources/shaders/3D/BoundingBoxOutlineShader.shader");

	BoundingBox2D Viewport = m_SceneData->Viewport;

	m_RenderFbo = FrameBuffer(Viewport.width(), Viewport.height(), 6);
	m_RenderFbo.AddAttachment(AttachmentTarget::Color, AttachmentStorage::Texture);
	m_RenderFbo.AddAttachment(AttachmentTarget::DepthStencil, AttachmentStorage::RenderBuffer);

	m_ResolveFbo = FrameBuffer(Viewport.width(), Viewport.height());
	m_ResolveFbo.AddAttachment(AttachmentTarget::Color, AttachmentStorage::Texture);

	m_MatricesUbo = UniformBuffer(2 * sizeof(glm::mat4));
	m_Camera = Camera(glm::vec3(2.2f, 1.6f, 2.2f), glm::vec3(0.0f, 1.0f, 0.0f), -135.0f, -24.6f);
	m_MatricesUbo.BindToPoint(MatricesBindingPoint);
	m_MatricesUbo.SetData(m_Camera.GetViewMatrix(), 0);
	m_MatricesUbo.SetData(m_Camera.GetPerspectiveMatrix(), sizeof(glm::mat4));

	m_LightsUbo = UniformBuffer(sizeof(DirectionalLightGPU));
	m_LightsUbo.BindToPoint(LightsBindingPoint);
	m_LightsUbo.SetData(m_DirectionalLight.ToGPUParameters(), 0);



}

RenderLayer3D::~RenderLayer3D()
{
	glDeleteVertexArrays(1, &m_EmptyVao);
}

void RenderLayer3D::OnUpdate(double ts)
{
	if (m_SceneData->ImGuiViewportSizeChanged)
		OnGuiViewportSizeChanged();

	processCameraInput(ts);
}

void RenderLayer3D::OnRender()
{
	BeginFrame();

	ReadSceneData();

	BindGPUBuffers();

	m_MatricesUbo.SetData(glm::value_ptr(m_Camera.GetViewMatrix()), sizeof(glm::mat4), 0);

	PhysicsData3D& state = *m_SceneData->PhysicsData3D;

	if (!state.FluidData.empty())
		DrawFluidParticles();

	if (m_SceneData->ShowBoundaryParticles && !state.BoundaryData.empty())
		DrawBoundaryParticles();

	if (m_SceneData->ShowParticleDomain)
		DrawBoundingBox(state.BoundaryParameters.ParticleDomain);

	EndFrame();

	WriteSceneData();
}

void RenderLayer3D::DrawFluidParticles()
{
	const FluidData3D& fluidData = m_SceneData->PhysicsData3D->FluidData;

	ShaderProgram& shader = selectFluidParticleShader();

	setFluidParticleShaderUniforms(shader);

	RenderCommand::DrawElementsInstanced(m_QuadVao, shader, fluidData.size());
}

void RenderLayer3D::DrawBoundaryParticles()
{
	const BoundaryData3D& boundaryData = m_SceneData->PhysicsData3D->BoundaryData;

	m_BoundaryParticleShader.SetUniform1f("u_BallRadius", PhysicsSolver3D::BoundaryParticleRadius);

	RenderCommand::DrawElementsInstanced(m_QuadVao, m_BoundaryParticleShader, boundaryData.size());
}

void RenderLayer3D::DrawBoundingBox(const BoundingBox3D& box)
{
	m_BoundingBoxOutlineShader.SetUniform3f("u_DomainMin", box.min());
	m_BoundingBoxOutlineShader.SetUniform3f("u_DomainMax", box.max());

	m_BoundingBoxOutlineShader.Bind();
	glBindVertexArray(m_EmptyVao);
	glDrawArrays(GL_LINES, 0, 24);
	glBindVertexArray(0);
}

void RenderLayer3D::BeginFrame()
{
	m_RenderFbo.Bind();

	glViewport(0, 0, (int)m_SceneData->Viewport.width(), (int)m_SceneData->Viewport.height());
	glEnable(GL_DEPTH_TEST);

	RenderCommand::Clear();
}

void RenderLayer3D::EndFrame()
{
	glDisable(GL_DEPTH_TEST);

	m_RenderFbo.Blit(m_ResolveFbo);
	m_RenderFbo.Unbind();
}

void RenderLayer3D::WriteSceneData()
{
	m_SceneData->FramebufferTextureId = m_ResolveFbo.GetColorTexture().GetId();
}

void RenderLayer3D::ReadSceneData()
{
}

void RenderLayer3D::BindGPUBuffers()
{
	const GPUSSBOIDs& ids = m_SceneData->PhysicsData3D->GPUSSBOIds;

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

	m_MatricesUbo.BindToPoint(MatricesBindingPoint);
	m_LightsUbo.BindToPoint(LightsBindingPoint);
}

ShaderProgram& RenderLayer3D::selectFluidParticleShader()
{
	if (m_SceneData->FluidParticleShader == FluidParticleShaderTypes::PlainShader)
		return m_PlainParticleShader;
	if (m_SceneData->FluidParticleShader == FluidParticleShaderTypes::SpecimenShader)
		return m_SpecimenParticleShader;
	if (m_SceneData->FluidParticleShader == FluidParticleShaderTypes::VelocityShader)
		return m_VelocityParticleShader;
	if (m_SceneData->FluidParticleShader == FluidParticleShaderTypes::SurfaceTensionShader)
		return m_SurfaceParticleShader;
	if (m_SceneData->FluidParticleShader == FluidParticleShaderTypes::DensityShader)
		return m_DensityParticleShader;

	return m_PlainParticleShader;
}

void RenderLayer3D::setFluidParticleShaderUniforms(ShaderProgram& shader)
{
	const FluidParameters3D& fluidParameters = m_SceneData->PhysicsData3D->FluidParameters;
	const FluidData3D& fluidData = m_SceneData->PhysicsData3D->FluidData;
	size_t specimenIndex = std::min((size_t)m_SceneData->SpecimenIndex, fluidData.size() - 1);

	if (m_SceneData->FluidParticleShader == FluidParticleShaderTypes::PlainShader)
	{
		shader.SetUniform3f("u_ParticleColor", m_SceneData->PlainParticleColor);
	}
	if (m_SceneData->FluidParticleShader == FluidParticleShaderTypes::SpecimenShader)
	{
		shader.SetUniform1i("u_SpecimenIndex", specimenIndex);
		shader.SetUniform1i("u_HighlightNeighbors", m_SceneData->HighlightSpecimenNeighbors);

		shader.SetUniform3f("u_ParticleColor", m_SceneData->PlainParticleColor);
		shader.SetUniform3f("u_SpecimenColor", m_SceneData->SpecimenParticleColor);
		shader.SetUniform3f("u_NeighborColor", m_SceneData->SpecimenNeighborColor);

		shader.SetUniform1f("u_SmoothingRadiusSquared", fluidParameters.SmoothingRadius * fluidParameters.SmoothingRadius);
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
	if (m_SceneData->FluidParticleShader == FluidParticleShaderTypes::DensityShader) {
		shader.SetUniform3f("u_ParticleColor", m_SceneData->PlainParticleColor);
		shader.SetUniform1f("u_MaxDensityDeviation", m_SceneData->MaxDensityDeviation);
	}

	shader.SetUniform1f("u_BallRadius", PhysicsSolver3D::FluidParticleRadius);
}

void RenderLayer3D::processCameraInput(double ts)
{
	std::shared_ptr<Window> window = Application::Get()->GetWindow();

	GLFWwindow* handle = window->Handle();

	if (glfwGetKey(handle, GLFW_KEY_W) == GLFW_PRESS)
		m_Camera.ProcessKeyboard(CameraMovement::FORWARD, ts);
	if (glfwGetKey(handle, GLFW_KEY_S) == GLFW_PRESS)
		m_Camera.ProcessKeyboard(CameraMovement::BACKWARD, ts);
	if (glfwGetKey(handle, GLFW_KEY_A) == GLFW_PRESS)
		m_Camera.ProcessKeyboard(CameraMovement::LEFT, ts);
	if (glfwGetKey(handle, GLFW_KEY_D) == GLFW_PRESS)
		m_Camera.ProcessKeyboard(CameraMovement::RIGHT, ts);
	if (glfwGetKey(handle, GLFW_KEY_SPACE) == GLFW_PRESS)
		m_Camera.ProcessKeyboard(CameraMovement::UP, ts);
	if (glfwGetKey(handle, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS)
		m_Camera.ProcessKeyboard(CameraMovement::DOWN, ts);
	if (glfwGetKey(handle, GLFW_KEY_J) == GLFW_PRESS)
		m_Camera.ProcessMouseMovement(-500 * ts, 0);
	if (glfwGetKey(handle, GLFW_KEY_L) == GLFW_PRESS)
		m_Camera.ProcessMouseMovement(500 * ts, 0);
	if (glfwGetKey(handle, GLFW_KEY_I) == GLFW_PRESS)
		m_Camera.ProcessMouseMovement(0, 500 * ts);
	if (glfwGetKey(handle, GLFW_KEY_K) == GLFW_PRESS)
		m_Camera.ProcessMouseMovement(0, -500 * ts);
}

void RenderLayer3D::OnGuiViewportSizeChanged()
{
	int width = m_SceneData->ContentRegionAvailValue.x;
	int height = m_SceneData->ContentRegionAvailValue.y;

	if (height != 0)
	{
		m_Camera.Aspect = (float)width / height;
		m_MatricesUbo.SetData(glm::value_ptr(m_Camera.GetPerspectiveMatrix()), sizeof(glm::mat4), sizeof(glm::mat4));
	}

	m_SceneData->Viewport = BoundingBox2D({ 0, 0 }, { width, height });

	m_RenderFbo.Resize(width, height);
	m_ResolveFbo.Resize(width, height);

	OnRender();
	m_SceneData->ImGuiViewportSizeChanged = false;
}

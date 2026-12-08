#include "RenderLayer3D.h"
#include "../../Application.h"

RenderLayer3D::RenderLayer3D(std::shared_ptr<SceneData3D> sceneData) : m_SceneData(sceneData)
{
	Primitive spherePrimitive = Primitives::Sphere(100);
	Primitive squarePrimitive = Primitives::NDCQuad();

	m_SphereVbo = VertexBuffer(spherePrimitive);
	m_SphereIbo = IndexBuffer(spherePrimitive);
	m_SphereVao.RecordVBOLayout(m_SphereVbo, { 3, 3, 2});
	m_SphereVao.RecordIndexBuffer(m_SphereIbo);
	
	m_TestShader = ShaderProgram("resources/shaders/3D/TestShader.shader");

	BoundingBox2D Viewport = m_SceneData->Viewport;

	m_RenderFbo = FrameBuffer(Viewport.width(), Viewport.height(), 6);
	m_RenderFbo.AddAttachment(AttachmentTarget::Color, AttachmentStorage::Texture);
	m_RenderFbo.AddAttachment(AttachmentTarget::DepthStencil, AttachmentStorage::RenderBuffer);

	m_ResolveFbo = FrameBuffer(Viewport.width(), Viewport.height());
	m_ResolveFbo.AddAttachment(AttachmentTarget::Color, AttachmentStorage::Texture);

	m_MatricesUbo = UniformBuffer(2 * sizeof(glm::mat4));
	m_MatricesUbo.BindToPoint(1);

	m_Camera = Camera(glm::vec3(4.0f, 3.0f, 4.0f), glm::vec3(0.0f, 1.0f, 0.0f), -135.0f, -27.95f);
	m_MatricesUbo.SetData(glm::value_ptr(m_Camera.GetViewMatrix()), sizeof(glm::mat4), 0);
	m_MatricesUbo.SetData(glm::value_ptr(m_Camera.GetPerspectiveMatrix()), sizeof(glm::mat4), sizeof(glm::mat4));
}

RenderLayer3D::~RenderLayer3D()
{
}

void RenderLayer3D::OnUpdate(double ts)
{
	if (m_SceneData->ImGuiViewportSizeChanged)
		OnGuiViewportSizeChanged();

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
	if (glfwGetKey(handle, GLFW_KEY_J))
		m_Camera.ProcessMouseMovement(-500 * ts, 0);
	if (glfwGetKey(handle, GLFW_KEY_L))
		m_Camera.ProcessMouseMovement(500 * ts, 0);
	if (glfwGetKey(handle, GLFW_KEY_I))
		m_Camera.ProcessMouseMovement(0, 500 * ts);
	if (glfwGetKey(handle, GLFW_KEY_K))
		m_Camera.ProcessMouseMovement(0, -500 * ts);
	
}

void RenderLayer3D::OnRender()
{
	BeginFrame();

	ReadSceneData();

	m_MatricesUbo.SetData(glm::value_ptr(m_Camera.GetViewMatrix()), sizeof(glm::mat4), 0);

	m_TestShader.SetUniformMat4f("u_Model", glm::mat4(1));
	RenderCommand::DrawElements(m_SphereVao, m_TestShader);

	EndFrame();

	WriteSceneData();
}

void RenderLayer3D::BeginFrame()
{
	m_RenderFbo.Bind();
	RenderCommand::Clear();
}

void RenderLayer3D::EndFrame()
{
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

	glViewport(0, 0, width, height);
	m_RenderFbo.Resize(width, height);
	m_ResolveFbo.Resize(width, height);


	OnRender();
	m_SceneData->ImGuiViewportSizeChanged = false;
}

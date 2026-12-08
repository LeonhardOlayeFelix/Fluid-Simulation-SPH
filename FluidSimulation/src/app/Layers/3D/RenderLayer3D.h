#pragma once
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <memory>

#include "../../../core/Layer.h"
#include "../../../core/abstraction/Includes.h"
#include "../../Data/3D/SceneData3D.h"
#include "../../Data/3D/BoundingBox3D.h"

class RenderLayer3D : public Layer
{
public:
	RenderLayer3D(std::shared_ptr<SceneData3D> sceneData);
	virtual ~RenderLayer3D() override;
	virtual void OnUpdate(double ts) override;
	virtual void OnRender() override;

	void BeginFrame();
	void EndFrame();
	void WriteSceneData();
	void ReadSceneData();
	void BindGPUBuffers();

	inline unsigned int GetFrameBufferTextureId() { return m_ResolveFbo.GetColorTexture().GetId(); };
	void DrawFluidParticles();
	void DrawBoundaryParticles();

	//Events
	void OnGuiViewportSizeChanged();



private:
	std::shared_ptr<SceneData3D> m_SceneData;

	Camera m_Camera;

	VertexArray m_SphereVao;
	VertexArray m_BoundaryCircleVao;
	VertexArray m_QuadVao;
	VertexArray m_ArrowVao;

	VertexBuffer m_SphereVbo;
	VertexBuffer m_BoundaryCircleVbo;
	VertexBuffer m_QuadVbo;
	VertexBuffer m_ArrowVbo;

	IndexBuffer m_SphereIbo;
	IndexBuffer m_BoundaryCircleIbo;
	IndexBuffer m_QuadIbo;
	IndexBuffer m_ArrowIbo;

	FrameBuffer m_RenderFbo;
	FrameBuffer m_ResolveFbo;

	ShaderProgram m_TestShader;

	UniformBuffer m_MatricesUbo;
};


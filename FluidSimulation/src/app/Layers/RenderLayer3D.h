#pragma once
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <memory>

#include "../../core/Layer.h"
#include "../../core/abstraction/Includes.h"
#include "../Data/SceneData3D.h"
#include "../Data/BoundingBox3D.h"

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
	void DrawBoundingBox(const BoundingBox3D& box);

	//Events
	void OnGuiViewportSizeChanged();

private:
	ShaderProgram& selectFluidParticleShader();
	void setFluidParticleShaderUniforms(ShaderProgram& shader);
	void processCameraInput(double ts);

private:
	std::shared_ptr<SceneData3D> m_SceneData;

	Camera m_Camera;

	DirectionalLight m_DirectionalLight;

	VertexArray m_QuadVao;
	VertexBuffer m_QuadVbo;
	IndexBuffer m_QuadIbo;

	unsigned int m_EmptyVao = 0;

	FrameBuffer m_RenderFbo;
	FrameBuffer m_ResolveFbo;

	ShaderProgram m_PlainParticleShader;
	ShaderProgram m_SpecimenParticleShader;
	ShaderProgram m_VelocityParticleShader;
	ShaderProgram m_SurfaceParticleShader;
	ShaderProgram m_DensityParticleShader;
	ShaderProgram m_BoundaryParticleShader;

	ShaderProgram m_BoundingBoxOutlineShader;

	UniformBuffer m_MatricesUbo;
	UniformBuffer m_LightsUbo;

	
	static constexpr unsigned int MatricesBindingPoint = 2; 
	static constexpr unsigned int LightsBindingPoint = 3;
};

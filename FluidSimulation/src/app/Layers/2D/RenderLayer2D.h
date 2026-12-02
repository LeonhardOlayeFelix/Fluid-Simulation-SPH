#pragma once
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <memory>

#include "../../../core/Layer.h"
#include "../../../core/abstraction/Includes.h"
#include "../../Data/2D/SceneData2D.h"


class RenderLayer2D : public Layer
{
public:
	RenderLayer2D(std::shared_ptr<SceneData2D> sceneData);
	virtual ~RenderLayer2D() override;
	virtual void OnUpdate(double ts) override;
	virtual void OnRender() override;

	void BeginFrame();
	void EndFrame();
	void WriteSceneData();
	void ReadSceneData();
	void UpdateFluidParticleInstanceBuffers(const FluidData2D& particles);
	void UpdateBoundaryParticleInstanceBuffers(const BoundaryData2D& particles);
	void BindGPUBuffers();

	inline unsigned int GetFrameBufferTextureId() { return m_ResolveFbo.GetColorTexture().GetId(); };
	void OnGuiViewportSizeChanged();
	void DrawFluidParticles(const FluidData2D& particles);
	void DrawBoundaryParticles(const BoundaryData2D& boundaryParticles);
	void DrawForceArrows(const FluidData2D& particles);
	void DrawKernelRadiusFallOff(glm::vec2 position);
	void DrawKernelRadiusOutline(glm::vec2 position);
	void DrawBoundingBox(BoundingBox2D box);

private:
	ShaderProgram& selectFluidParticleShader();
	void setFluidParticleShaderUniforms(ShaderProgram& shader);
	float getAspectRatio();
	float getMaxForceLength(const FluidData2D& particles);

private:
	std::shared_ptr<SceneData2D> m_SceneData;

	bool m_FirstCall = true;

	VertexArray m_CircleVao;
	VertexArray m_BoundaryCircleVao;
	VertexArray m_QuadVao;
	VertexArray m_ArrowVao;

	VertexBuffer m_CircleVbo;
	VertexBuffer m_BoundaryCircleVbo;
	VertexBuffer m_QuadVbo;
	VertexBuffer m_ArrowVbo;



	//Instance Vbos
	VertexBuffer m_FluidTranslationsInstanceVbo;
	VertexBuffer m_BoundaryTranslationsInstanceVbo;
	VertexBuffer m_FluidForceDensityInstanceVbo;
	VertexBuffer m_FluidVelocityInstanceVbo;
	VertexBuffer m_FluidColorFieldInstanceVbo;

	IndexBuffer m_CircleIbo;
	IndexBuffer m_BoundaryCircleIbo;
	IndexBuffer m_QuadIbo;
	IndexBuffer m_ArrowIbo;

	FrameBuffer m_RenderFbo;
	FrameBuffer m_RenderFbo2;

	FrameBuffer m_ResolveFbo;
	FrameBuffer m_ResolveFbo2;

	//particle shaders
	ShaderProgram m_PlainParticleShader;
	ShaderProgram m_SpecimenParticleShader;
	ShaderProgram m_VelocityParticleShader;
	ShaderProgram m_SurfaceParticleShader;
	ShaderProgram m_BoundaryParticleShader;

	ShaderProgram m_KernelRadiusFallOffShader;
	ShaderProgram m_KernelRadiusOutlineShader;
	ShaderProgram m_BoundingBoxOutlineShader;
	ShaderProgram m_ArrowShader;

	ShaderProgram m_ComputeShader;
	ShaderProgram m_TestingShader;

	Texture m_Texture1;


	UniformBuffer m_MatricesUbo;

};


#pragma once
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

struct BoundingBox3D
{
private:
	glm::vec3 m_Min{};
	glm::vec3 m_Max{};

public:
	BoundingBox3D() = default;
	BoundingBox3D(glm::vec3 xminyminzmin, glm::vec3 xmaxymaxzmax) : m_Min(xminyminzmin), m_Max(xmaxymaxzmax) {};

	inline void SetMin(glm::vec3 xminyminzmin) { m_Min = xminyminzmin; }
	inline void SetMax(glm::vec3 xmaxymaxzmax) { m_Max = xmaxymaxzmax; }

	inline float xmin() const { return m_Min.x; }
	inline float ymin() const { return m_Min.y; }
	inline float zmin() const { return m_Min.z; }
	inline float xmax() const { return m_Max.x; }
	inline float ymax() const { return m_Max.y; }
	inline float zmax() const { return m_Max.z; }
	inline float width() const { return m_Max.x - m_Min.x; }
	inline float height() const { return m_Max.y - m_Min.y; }
	inline float depth() const { return m_Max.z - m_Min.z; }
	inline float xcentre() const { return m_Min.x + width() / 2; }
	inline float ycentre() const { return m_Min.y + height() / 2; }
	inline float zcentre() const { return m_Min.z + depth() / 2; }
	inline float left() const { return xcentre() - width() / 2; }
	inline float right() const { return xcentre() + width() / 2; }
	inline float down() const { return ycentre() - height() / 2; }
	inline float up() const { return ycentre() + height() / 2; }
	inline float back() const { return zcentre() - depth() / 2; }  // -z
	inline float front() const { return zcentre() + depth() / 2; } // +z, towards the default OpenGL camera
	inline BoundingBox3D GetCopyScaledAboutCentre(float d) const
	{
		glm::vec3 centre = 0.5f * (m_Min + m_Max);
		return BoundingBox3D(centre + d * (m_Min - centre), centre + d * (m_Max - centre));
	}
	inline BoundingBox3D getInset(float d) const { return BoundingBox3D(m_Min + glm::vec3(d), m_Max - glm::vec3(d)); }

	inline glm::vec3 centre() const { return { xcentre(), ycentre(), zcentre() }; }
	inline glm::vec3 size() const { return { width(), height(), depth() }; }
	inline glm::vec3 min() const { return m_Min; }
	inline glm::vec3 max() const { return m_Max; }
	inline glm::vec3 ndcScaleFactor() const { return { width() / 2, height() / 2, depth() / 2 }; };
	inline glm::vec3 ndcTranslation() const { return { xcentre(), ycentre(), zcentre() }; };
	inline glm::mat4 ndcTransform() const
	{
		glm::vec3 scale = ndcScaleFactor();
		glm::vec3 translation = ndcTranslation();

		glm::mat4 model = glm::mat4(1);
		model = glm::translate(model, translation);
		model = glm::scale(model, scale);

		return model;
	}

};
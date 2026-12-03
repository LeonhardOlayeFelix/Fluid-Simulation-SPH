#pragma once
#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <array>
#include <vector>

class ShaderStorageBuffer
{
private:
	unsigned int m_Id{};
	unsigned int m_Size{ };

public:
	ShaderStorageBuffer() = default;
	ShaderStorageBuffer(const void* data, size_t size);

	template<size_t N>
	ShaderStorageBuffer(const std::array<float, N>& data) : ShaderStorageBuffer(data.data(), N * sizeof(float)) {};
	
	template<typename T>
	ShaderStorageBuffer(const std::vector<T>& data) : ShaderStorageBuffer(data.data(), data.size() * sizeof(T)) {};

	void Bind() const;
	void Unbind() const;
	void BindBase(unsigned int index) const;
	void ClearData(const void* value);
	void UpdateData(const void* data, size_t size);
	void UpdateSubData(size_t offset, const void* data, size_t size);
	void ReadSubData(size_t offset, void* destination, size_t size) const;

	static ShaderStorageBuffer CreateEmpty(size_t size = 0);

	~ShaderStorageBuffer();
	ShaderStorageBuffer(const ShaderStorageBuffer& other) = delete;
	ShaderStorageBuffer& operator=(const ShaderStorageBuffer& other) = delete;
	ShaderStorageBuffer(ShaderStorageBuffer&& other) noexcept;
	ShaderStorageBuffer& operator=(ShaderStorageBuffer&& other) noexcept;

	inline unsigned int GetSize() const { return m_Size; };
	inline unsigned int GetId() const { return m_Id; };

};


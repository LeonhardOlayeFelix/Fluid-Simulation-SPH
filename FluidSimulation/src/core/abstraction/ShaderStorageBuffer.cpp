#include "ShaderStorageBuffer.h"

ShaderStorageBuffer::ShaderStorageBuffer(const void* data, size_t size) : m_Size(size)
{
    glGenBuffers(1, &m_Id);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, m_Id);
    glBufferData(GL_SHADER_STORAGE_BUFFER, size, data, GL_DYNAMIC_COPY);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);
}

void ShaderStorageBuffer::Bind() const
{
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, m_Id);
}

void ShaderStorageBuffer::Unbind() const
{
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);
}

void ShaderStorageBuffer::BindBase(unsigned int index) const
{
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, index, m_Id);
}

void ShaderStorageBuffer::UpdateData(const void* data, size_t size)
{
    m_Size = size;
    Bind();
    glBufferData(GL_SHADER_STORAGE_BUFFER, size, data, GL_DYNAMIC_COPY);
    Unbind();
}

void ShaderStorageBuffer::UpdateSubData(size_t offset, const void* data, size_t size)
{
    Bind();
    glBufferSubData(GL_SHADER_STORAGE_BUFFER, offset, size, data);
    Unbind();
}

void ShaderStorageBuffer::ReadSubData(size_t offset, void* destination, size_t size) const
{
    Bind();
    glGetBufferSubData(GL_SHADER_STORAGE_BUFFER, offset, size, destination);
    Unbind();
}

ShaderStorageBuffer ShaderStorageBuffer::CreateEmpty(size_t size)
{
    ShaderStorageBuffer ssbo;
    glGenBuffers(1, &ssbo.m_Id);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, ssbo.m_Id);
    glBufferData(GL_SHADER_STORAGE_BUFFER, size, nullptr, GL_DYNAMIC_COPY);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);
    ssbo.m_Size = size;

    return ssbo;
}

ShaderStorageBuffer::~ShaderStorageBuffer()
{
    if (m_Id != 0) glDeleteBuffers(1, &m_Id);
}

ShaderStorageBuffer::ShaderStorageBuffer(ShaderStorageBuffer && other) noexcept
{
    m_Id = other.m_Id;
    m_Size = other.m_Size;

    other.m_Id = 0;
    other.m_Size = 0;
}

ShaderStorageBuffer& ShaderStorageBuffer::operator=(ShaderStorageBuffer && other) noexcept
{
    if (this == &other) return *this;

    if (m_Id != 0) glDeleteBuffers(1, &m_Id);

    m_Id = other.m_Id;
    m_Size = other.m_Size;

    other.m_Id = 0;
    other.m_Size = 0;

    return *this;
}

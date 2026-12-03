#include "ShaderStorageBuffer.h"

ShaderStorageBuffer::ShaderStorageBuffer(const void* data, size_t size) : m_Size(size)
{
    glCreateBuffers(1, &m_Id);
    glNamedBufferData(m_Id, size, data, GL_DYNAMIC_COPY);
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

void ShaderStorageBuffer::ClearData(const void* value)
{
    glClearNamedBufferData(m_Id, GL_R32UI, GL_RED_INTEGER, GL_UNSIGNED_INT, &value);
}

void ShaderStorageBuffer::UpdateData(const void* data, size_t size)
{
    m_Size = size;
    glNamedBufferData(m_Id, size, data, GL_DYNAMIC_COPY);
}

void ShaderStorageBuffer::UpdateSubData(size_t offset, const void* data, size_t size)
{
    glNamedBufferSubData(m_Id, offset, size, data);
}

void ShaderStorageBuffer::ReadSubData(size_t offset, void* destination, size_t size) const
{
    glGetNamedBufferSubData(m_Id, offset, size, destination);
}

ShaderStorageBuffer ShaderStorageBuffer::CreateEmpty(size_t size)
{
    ShaderStorageBuffer ssbo;
    glCreateBuffers(1, &ssbo.m_Id);
    glNamedBufferData(ssbo.m_Id, size, nullptr, GL_DYNAMIC_COPY);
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

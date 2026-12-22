#include "Amberpch.h"

#include "AmberRendering/Resources/Shader.h"

#include <GL/glew.h>

#include "AmberRendering/Resources/EUniformType.h"
#include "AmberRendering/Resources/Texture.h"

AmberRendering::Resources::Shader::Shader(std::string p_filePath, uint32_t p_id) :
ID(p_id),
Path(std::move(p_filePath))
{
	QueryUniforms();
}

AmberRendering::Resources::Shader::~Shader()
{
	glDeleteProgram(ID);
}

void AmberRendering::Resources::Shader::QueryUniforms()
{
	Uniforms.clear();
	m_uniformLocationCache.clear();

	GLint activeUniformsCount = 0;

	glGetProgramiv(ID, GL_ACTIVE_UNIFORMS, &activeUniformsCount);

	std::vector<GLchar> nameData(256);

	for (int i = 0; i < activeUniformsCount; i++)
	{
		GLint arraySize      = 0;
		GLenum type          = 0;
		GLsizei length       = 0;

		glGetActiveUniform(ID, i, static_cast<GLsizei>(nameData.size()), &length, &arraySize, &type, &nameData[0]);

		const std::string uniformName((nameData.data()), length);

		if (!IsEngineUBOUniform(uniformName))
		{
			std::any defaultValue;

			switch (static_cast<EUniformType>(type))
			{
			case EUniformType::UNIFORM_BOOL:         defaultValue = std::make_any<bool>(GetUniformInt(uniformName));       break;
			case EUniformType::UNIFORM_INT:          defaultValue = std::make_any<int>(GetUniformInt(uniformName));        break;
			case EUniformType::UNIFORM_FLOAT:        defaultValue = std::make_any<float>(GetUniformFloat(uniformName));    break;
			case EUniformType::UNIFORM_FLOAT_VEC2:   defaultValue = std::make_any<glm::vec2>(GetUniformVec2(uniformName)); break;
			case EUniformType::UNIFORM_FLOAT_VEC3:   defaultValue = std::make_any<glm::vec3>(GetUniformVec3(uniformName)); break;
			case EUniformType::UNIFORM_FLOAT_VEC4:   defaultValue = std::make_any<glm::vec4>(GetUniformVec4(uniformName)); break;
			case EUniformType::UNIFORM_FLOAT_MAT3:   defaultValue = std::make_any<glm::mat3>(GetUniformMat3(uniformName)); break;
			case EUniformType::UNIFORM_FLOAT_MAT4:   defaultValue = std::make_any<glm::mat4>(GetUniformMat4(uniformName)); break;
			case EUniformType::UNIFORM_SAMPLER_2D:   defaultValue = std::make_any<Texture*>(nullptr);                      break;
			case EUniformType::UNIFORM_SAMPLER_CUBE: defaultValue = std::make_any<Texture*>(nullptr);                      break;
			}

			if (defaultValue.has_value())
			{
				Uniforms.push_back
				({
					static_cast<EUniformType>(type),
					uniformName,
					GetUniformLocation(nameData.data()),
					defaultValue
				});
			}
		}
	}
}

void AmberRendering::Resources::Shader::Bind() const
{
	glUseProgram(ID);
}

void AmberRendering::Resources::Shader::Unbind() const
{
	glUseProgram(0);
}

void AmberRendering::Resources::Shader::SetUniformIntPointer(const std::string_view p_name, int p_count, const int* p_value)
{
	glUniform1iv(GetUniformLocation(p_name), p_count, p_value);
}

void AmberRendering::Resources::Shader::SetUniformInt(const std::string_view p_name, const int p_value)
{
	glUniform1i(GetUniformLocation(p_name), p_value);
}

void AmberRendering::Resources::Shader::SetUniformFloat(const std::string_view p_name, const float p_value)
{
	glUniform1f(GetUniformLocation(p_name), p_value);
}

void AmberRendering::Resources::Shader::SetUniform4Float(const std::string_view p_name, const float p_v0, const float p_v1, const float p_v2, const float p_v3)
{
	glUniform4f(GetUniformLocation(p_name), p_v0, p_v1, p_v2, p_v3);
}

void AmberRendering::Resources::Shader::SetUniformVec2(const std::string_view p_name, const glm::vec2& p_vec2)
{
	glUniform2f(GetUniformLocation(p_name), p_vec2.x, p_vec2.y);
}

void AmberRendering::Resources::Shader::SetUniformVec3(const std::string_view p_name, const glm::vec3& p_vec3)
{
	glUniform3f(GetUniformLocation(p_name), p_vec3.x, p_vec3.y, p_vec3.z);
}

void AmberRendering::Resources::Shader::SetUniformVec4(const std::string_view p_name, const glm::vec4& p_vec4)
{
	glUniform4f(GetUniformLocation(p_name), p_vec4.x, p_vec4.y, p_vec4.z, p_vec4.w);
}

void AmberRendering::Resources::Shader::SetUniformMat3(const std::string_view p_name, const glm::mat3& p_mat3)
{
	glUniformMatrix3fv(GetUniformLocation(p_name), 1, GL_FALSE, &p_mat3[0][0]);
}

void AmberRendering::Resources::Shader::SetUniformMat4(const std::string_view p_name, const glm::mat4& p_mat4)
{
	glUniformMatrix4fv(GetUniformLocation(p_name), 1, GL_FALSE, &p_mat4[0][0]);
}

int AmberRendering::Resources::Shader::GetUniformInt(const std::string& p_name)
{
	int value;
	glGetUniformiv(ID, GetUniformLocation(p_name), &value);
	return value;
}

float AmberRendering::Resources::Shader::GetUniformFloat(const std::string& p_name)
{
	float value;
	glGetUniformfv(ID, GetUniformLocation(p_name), &value);
	return value;
}

glm::vec2 AmberRendering::Resources::Shader::GetUniformVec2(const std::string& p_name)
{
	GLfloat values[2];
	glGetUniformfv(ID, GetUniformLocation(p_name), values);
	return reinterpret_cast<glm::vec2&>(values);
}

glm::vec3 AmberRendering::Resources::Shader::GetUniformVec3(const std::string& p_name)
{
	GLfloat values[3];
	glGetUniformfv(ID, GetUniformLocation(p_name), values);
	return reinterpret_cast<glm::vec3&>(values);
}

glm::vec4 AmberRendering::Resources::Shader::GetUniformVec4(const std::string& p_name)
{
	GLfloat values[4];
	glGetUniformfv(ID, GetUniformLocation(p_name), values);
	return reinterpret_cast<glm::vec4&>(values);
}

glm::mat3 AmberRendering::Resources::Shader::GetUniformMat3(const std::string& p_name)
{
	GLfloat values[9];
	glGetUniformfv(ID, GetUniformLocation(p_name), values);
	return reinterpret_cast<glm::mat3&>(values);
}

glm::mat4 AmberRendering::Resources::Shader::GetUniformMat4(const std::string& p_name)
{
	GLfloat values[16];
	glGetUniformfv(ID, GetUniformLocation(p_name), values);
	return reinterpret_cast<glm::mat4&>(values);
}

const AmberRendering::Resources::UniformInfo* AmberRendering::Resources::Shader::GetUniformInfo(const std::string& p_name) const
{
	auto predicate = [p_name](const UniformInfo& p_element)
	{
		return p_name == p_element.Name;
	};

	const auto result = std::find_if(Uniforms.begin(), Uniforms.end(), predicate);

	if (result != Uniforms.end())
	{
		return &*result;
	}

	return nullptr;
}

bool AmberRendering::Resources::Shader::IsEngineUBOUniform(const std::string& p_uniformName)
{
	return p_uniformName.rfind("ubo_", 0) == 0;
}

uint32_t AmberRendering::Resources::Shader::GetUniformLocation(const std::string_view p_name)
{
	if (const auto found = m_uniformLocationCache.find(p_name); found != m_uniformLocationCache.end())
	{
		return found->second;
	}

	const std::string name(p_name);
	const int32_t location = glGetUniformLocation(ID, name.c_str());
	if (location == -1)
	{
		std::cout << "Warning: uniform doesn't exist" << std::endl;
	}

	m_uniformLocationCache.emplace(name, location);

	return location;
}

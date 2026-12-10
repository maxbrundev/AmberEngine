#pragma once

#include <functional>
#include <map>
#include <string>
#include <string_view>
#include <vector>

#include <glm/glm.hpp>

#include "AmberRendering/Resources/UniformInfo.h"

namespace AmberRendering::Resources::Loaders
{
	class ShaderLoader;
}

namespace AmberRendering::Resources
{
	class Shader
	{
		friend class Loaders::ShaderLoader;

	public:
		void QueryUniforms();

		void Bind() const;
		void Unbind() const;

		void SetUniformIntPointer(const std::string_view p_name, int p_count, const int* p_value);
		void SetUniformInt(const std::string_view p_name, const int p_value);
		void SetUniformFloat(const std::string_view p_name, const float p_value);
		void SetUniform4Float(const std::string_view p_name, const float p_v0, const float p_v1, const float p_v2, const float p_v3);
		void SetUniformVec2(const std::string_view p_name, const glm::vec2& p_vec2);
		void SetUniformVec3(const std::string_view p_name, const glm::vec3& p_vec3);
		void SetUniformVec4(const std::string_view p_name, const glm::vec4& p_vec4);
		void SetUniformMat3(const std::string_view p_name, const glm::mat3& p_mat3);
		void SetUniformMat4(const std::string_view p_name, const glm::mat4& p_mat4);

		int GetUniformInt(const std::string& p_name);
		float GetUniformFloat(const std::string& p_name);
		glm::vec2 GetUniformVec2(const std::string& p_name);
		glm::vec3 GetUniformVec3(const std::string& p_name);
		glm::vec4 GetUniformVec4(const std::string& p_name);
		glm::mat3 GetUniformMat3(const std::string& p_name);
		glm::mat4 GetUniformMat4(const std::string& p_name);

		const UniformInfo* GetUniformInfo(const std::string& p_name) const;

	private:
		Shader(std::string p_filePath, uint32_t p_id);
		~Shader();

		bool IsEngineUBOUniform(const std::string& p_uniformName);
		uint32_t GetUniformLocation(const std::string_view p_name);

	public:
		const uint32_t ID;
		const std::string Path;
		std::vector<UniformInfo> Uniforms;

	private:
		std::map<std::string, uint32_t, std::less<>> m_uniformLocationCache;
	};
}

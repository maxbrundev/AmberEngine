#pragma once

#include "AmberCore/API/ISerializable.h"
#include "AmberRendering/Resources/Shader.h"
#include "AmberRendering/Resources/Texture.h"

namespace AmberCore::Resources
{
	class Material : public AmberCore::API::ISerializable
	{
	public:
		Material();
		~Material();

		void Bind(const AmberRendering::Resources::Texture* p_emptyTexture) const;
		void Unbind() const;

		bool HasShader() const;
		void FillUniform();
		void UpdateUniforms();

		template<typename T>
		void SetUniform(const std::string p_key, const T& p_value)
		{
			if (m_uniformsData.find(p_key) != m_uniformsData.end())
			{
				m_uniformsData[p_key] = std::any(p_value);
			}
		}

		template<typename T>
		T GetUniform(const std::string& p_key) const
		{
			if (const auto uniform = m_uniformsData.find(p_key); uniform != m_uniformsData.end())
			{
				if (const T* value = std::any_cast<T>(&uniform->second))
				{
					return *value;
				}
			}

			return T();
		}

		void SetShader(AmberRendering::Resources::Shader* p_shader);
		void SetBlendable(bool p_blendable);
		void SetAdditive(bool p_additive);
		void SetBackFaceCulling(bool p_backFaceCulling);
		void SetFrontFaceCulling(bool p_frontFaceCulling);
		void SetDepthTest(bool p_depthTest);
		void SetDepthWriting(bool p_depthWriting);
		void SetColorWriting(bool p_colorWriting);
		void SetGPUInstances(uint64_t p_instances);
		void SetName(std::string p_name);

		AmberRendering::Resources::Shader* GetShader() const;
		const std::string& GetName();
		std::map<std::string, std::any>& GetUniformsData();
		bool IsBlendable() const;
		bool IsAdditive() const;
		bool HasBackFaceCulling() const;
		bool HasFrontFaceCulling() const;
		bool HasDepthTest() const;
		bool HasDepthWriting() const;
		bool HasColorWriting() const;

		int GetGPUInstances() const;

		uint8_t GenerateStateMask() const;

		void OnSerialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_node) override;
		void OnDeserialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_node) override;

		const std::string Path;

	private:
		AmberRendering::Resources::Shader* m_shader = nullptr;

		std::map<std::string, std::any> m_uniformsData;

		bool m_blendable        = false;
		bool m_additive         = false;
		bool m_backFaceCulling  = true;
		bool m_frontFaceCulling = false;
		bool m_depthTest        = true;
		bool m_depthWriting     = true;
		bool m_colorWriting     = true;

		int m_gpuInstances = 1;

		std::string m_name;
	};
}

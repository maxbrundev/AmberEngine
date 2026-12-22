#include "Amberpch.h"

#include "AmberCore/ECS/Components/CMaterialRenderer.h"

#include "AmberCore/ECS/Actor.h"
#include "AmberCore/ECS/Components/CModelRenderer.h"
#include "AmberCore/Helpers/GUIDrawer.h"
#include "AmberCore/Helpers/Serializer.h"
#include "AmberCore/ResourceManagement/MaterialManager.h"
#include "AmberCore/ResourceManagement/TextureManager.h"
#include "AmberDebug/Logger.h"
#include "AmberTools/Global/ServiceLocator.h"
#include "AmberTools/Utils/PathParser.h"
#include "AmberUI/Widgets/ButtonSmall.h"
#include "AmberUI/Widgets/Group.h"
#include "AmberUI/Widgets/Text.h"
#include "AmberUI/Widgets/TextColored.h"

AmberTools::Eventing::Event<const std::string&, const std::string&> AmberCore::ECS::Components::CMaterialRenderer::MATERIAL_FILES_GENERATION_REQUESTED_EVENT;

AmberCore::ECS::Components::CMaterialRenderer::CMaterialRenderer(Actor& p_owner) :
AComponent(p_owner)
{
	m_materials.fill(nullptr);
	UpdateMaterialList();
}

void AmberCore::ECS::Components::CMaterialRenderer::GenerateModelMaterials(const std::string& p_shaderPath)
{
	if (CModelRenderer* modelRenderer = Owner.GetComponent<CModelRenderer>(); modelRenderer && modelRenderer->GetModel())
	{
		uint8_t materialIndex = 0;

		std::string modelName = AmberTools::Utils::PathParser::GetElementName(modelRenderer->GetModel()->Path);

		if (const size_t extensionPosition = modelName.find_last_of('.'); extensionPosition != std::string::npos)
		{
			modelName = modelName.substr(0, extensionPosition);
		}

		const std::string materialFolder = "Materials\\" + modelName + "\\";
		const std::string modelFolder = AmberTools::Utils::PathParser::GetContainingFolder(modelRenderer->GetModel()->Path);

		for (const std::string& materialName : modelRenderer->GetModel()->GetMaterialNames())
		{
			if (materialIndex >= MAX_MATERIAL_COUNT)
			{
				break;
			}

			// Material indices come from the model meshes, a skipped material keeps its slot.
			if (materialName.empty())
			{
				materialIndex++;
				continue;
			}

			const std::string materialPath = materialFolder + materialName + ".aemat";

			MATERIAL_FILES_GENERATION_REQUESTED_EVENT.Invoke(materialPath, p_shaderPath);

			AmberCore::Resources::Material* mat = AmberTools::Global::ServiceLocator::Get<AmberCore::ResourceManagement::MaterialManager>()[materialPath];
			m_materials[materialIndex] = mat;

			for (auto [type, path] : modelRenderer->GetModel()->LoadedTextureData[materialIndex])
			{
				AmberRendering::Resources::Texture* texture = AmberTools::Global::ServiceLocator::Get<AmberCore::ResourceManagement::TextureManager>().GetResource(modelFolder + path);

				switch (type)
				{
				case AmberRendering::Resources::ETextureType::DIFFUSE_MAP:
					mat->SetUniform("u_DiffuseMap", texture);
					mat->SetUniform("u_AlbedoMap", texture);
					break;
				case AmberRendering::Resources::ETextureType::SPECULAR_MAP:
					mat->SetUniform("u_SpecularMap", texture);
					break;
				case AmberRendering::Resources::ETextureType::NORMAL_MAP:
					mat->SetUniform("u_NormalMap", texture);
					mat->SetUniform("u_EnableNormalMapping", texture != nullptr);
					break;
				case AmberRendering::Resources::ETextureType::MASK_MAP:
					mat->SetUniform("u_MaskMap", texture);
					break;
				case AmberRendering::Resources::ETextureType::METALLIC_MAP:
					mat->SetUniform("u_MetallicMap", texture);
					break;
				case AmberRendering::Resources::ETextureType::ROUGHNESS_MAP:
					mat->SetUniform("u_RoughnessMap", texture);
					break;
				case AmberRendering::Resources::ETextureType::AMBIENT_OCCLUSION_MAP:
					mat->SetUniform("u_AmbientOcclusionMap", texture);
					break;
				case AmberRendering::Resources::ETextureType::EMISSIVE_MAP:
					mat->SetUniform("u_EmissiveMap", texture);
					break;
				}
			}

			materialIndex++;
		}
	}
}

void AmberCore::ECS::Components::CMaterialRenderer::FillWithMaterial(AmberCore::Resources::Material& p_material)
{
	for (uint8_t i = 0; i < m_materials.size(); i++)
	{
		m_materials[i] = &p_material;
	}
}

void AmberCore::ECS::Components::CMaterialRenderer::FillWithMaterials(const MaterialList& p_materialList)
{
	for (uint8_t i = 0; i < m_materials.size(); i++)
	{
		m_materials[i] = p_materialList[i];
	}
}

void AmberCore::ECS::Components::CMaterialRenderer::SetMaterialAtIndex(uint8_t p_index, AmberCore::Resources::Material& p_material)
{
	if (p_index >= MAX_MATERIAL_COUNT)
	{
		AE_LOG_ERROR("SetMaterialAtIndex: index " + std::to_string(p_index) + " is out of range, the maximum is " + std::to_string(MAX_MATERIAL_COUNT - 1));

		return;
	}

	m_materials[p_index] = &p_material;
}

AmberCore::Resources::Material* AmberCore::ECS::Components::CMaterialRenderer::GetMaterialAtIndex(uint8_t p_index) const
{
	return m_materials.at(p_index);
}

void AmberCore::ECS::Components::CMaterialRenderer::RemoveMaterialAtIndex(uint8_t p_index)
{
	if (p_index < m_materials.size())
	{
		m_materials[p_index] = nullptr;
	}
}

void AmberCore::ECS::Components::CMaterialRenderer::RemoveMaterialByInstance(AmberCore::Resources::Material& p_instance)
{
	for (uint8_t i = 0; i < m_materials.size(); i++)
	{
		if (m_materials[i] == &p_instance)
		{
			m_materials[i] = nullptr;
		}
	}
}

void AmberCore::ECS::Components::CMaterialRenderer::RemoveAllMaterials()
{
	for (uint8_t i = 0; i < m_materials.size(); i++)
	{
		m_materials[i] = nullptr;
	}
}

void AmberCore::ECS::Components::CMaterialRenderer::UpdateMaterialList()
{
	if (CModelRenderer* modelRenderer = Owner.GetComponent<CModelRenderer>(); modelRenderer && modelRenderer->GetModel())
	{
		uint8_t materialIndex = 0;

		for (const std::string& materialName : modelRenderer->GetModel()->GetMaterialNames())
		{
			if (materialIndex >= MAX_MATERIAL_COUNT)
			{
				const std::string& modelPath = modelRenderer->GetModel()->Path;

				AE_LOG_WARNING("Model '" + modelPath + "' contains more than " + std::to_string(MAX_MATERIAL_COUNT) + " materials, the extra ones are ignored");

				break;
			}

			m_materialNames[materialIndex++] = materialName;
		}

		for (uint8_t i = materialIndex; i < MAX_MATERIAL_COUNT; i++)
		{
			m_materialNames[i] = "";
		}
	}
}

void AmberCore::ECS::Components::CMaterialRenderer::SetUserMatrixElement(uint32_t p_row, uint32_t p_column, float p_value)
{
	if (p_row < 4 && p_column < 4)
	{
		m_userMatrix[p_row][p_column] = p_value;
	}
}

float AmberCore::ECS::Components::CMaterialRenderer::GetUserMatrixElement(uint32_t p_row, uint32_t p_column) const
{
	if (p_row < 4 && p_column < 4)
	{
		return m_userMatrix[p_row][p_column];
	}

	return 0.0f;
}

const AmberCore::ECS::Components::CMaterialRenderer::MaterialList& AmberCore::ECS::Components::CMaterialRenderer::GetMaterials() const
{
	return m_materials;
}

const glm::mat4& AmberCore::ECS::Components::CMaterialRenderer::GetUserMatrix() const
{
	return m_userMatrix;
}

std::string AmberCore::ECS::Components::CMaterialRenderer::GetName()
{
	return "Material Renderer";
}

void AmberCore::ECS::Components::CMaterialRenderer::OnSerialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_node)
{
	tinyxml2::XMLNode* materialsNode = p_doc.NewElement("materials");
	p_node->InsertEndChild(materialsNode);

	CModelRenderer* modelRenderer = Owner.GetComponent<CModelRenderer>();
	uint8_t elementsToSerialize = modelRenderer && modelRenderer->GetModel() ? (uint8_t)std::min(modelRenderer->GetModel()->GetMaterialNames().size(), (size_t)MAX_MATERIAL_COUNT) : 0;

	for (uint8_t i = 0; i < elementsToSerialize; ++i)
	{
		Helpers::Serializer::SerializeMaterial(p_doc, materialsNode, "material", m_materials[i]);
	}
}

void AmberCore::ECS::Components::CMaterialRenderer::OnDeserialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_node)
{
	tinyxml2::XMLNode* materialsRoot = p_node->FirstChildElement("materials");
	if (materialsRoot)
	{
		tinyxml2::XMLElement* currentMaterial = materialsRoot->FirstChildElement("material");

		uint8_t materialIndex = 0;

		while (currentMaterial && materialIndex < MAX_MATERIAL_COUNT)
		{
			if (AmberCore::Resources::Material* material = AmberTools::Global::ServiceLocator::Get<AmberCore::ResourceManagement::MaterialManager>()[currentMaterial->GetText()])
			{
				m_materials[materialIndex] = material;
			}

			currentMaterial = currentMaterial->NextSiblingElement("material");
			++materialIndex;
		}
	}

	UpdateMaterialList();
}

namespace
{
	void DrawMaterialWidgets(AmberUI::WidgetContainer& p_root, AmberCore::Resources::Material*& p_material, const std::string& p_materialName)
	{
		AmberUI::Widgets::TextColored& materialNameTextColored = p_root.CreateWidget<AmberUI::Widgets::TextColored>("Material", AmberCore::Helpers::GUIDrawer::TITLE_COLOR);

		AmberUI::Widgets::Group& group = p_root.CreateWidget<AmberUI::Widgets::Group>();

		AmberUI::Widgets::Text& materialPathText = group.CreateWidget<AmberUI::Widgets::Text>(p_material ? p_material->Path : "Empty");

		materialPathText.AddDragDropTarget("File").DataReceivedEvent += [&materialPathText, &p_material](auto p_receivedData)
		{
			if (AmberTools::Utils::PathParser::GetFileType(p_receivedData.first) == AmberTools::Utils::PathParser::EFileType::MATERIAL)
			{
				if (AmberCore::Resources::Material* resource = AmberTools::Global::ServiceLocator::Get<AmberCore::ResourceManagement::MaterialManager>().GetResource(p_receivedData.first); resource)
				{
					p_material = resource;
					materialPathText.Content = p_receivedData.first;
				}
			}
		};

		materialPathText.LineBreak = false;

		AmberUI::Widgets::ButtonSmall& clearButtonSmall = group.CreateWidget<AmberUI::Widgets::ButtonSmall>("Clear");
		clearButtonSmall.IdleBackgroundColor = AmberCore::Helpers::GUIDrawer::CLEAR_BUTTON_COLOR;
		clearButtonSmall.ClickedEvent += [&materialPathText, &p_material]
		{
			p_material = nullptr;
			materialPathText.Content = "Empty";
		};

		auto updateMaterialWidgets = [&p_materialName, &materialNameTextColored, &materialPathText, &clearButtonSmall]
		{
			bool isEnabled = !p_materialName.empty();

			materialNameTextColored.Enabled = isEnabled;
			materialPathText.Enabled = isEnabled;
			clearButtonSmall.Enabled = isEnabled;

			materialNameTextColored.Content = p_materialName;
		};

		updateMaterialWidgets();

		group.DrawnEvent += updateMaterialWidgets;
	}
}

void AmberCore::ECS::Components::CMaterialRenderer::OnInspector(AmberUI::WidgetContainer& p_root)
{
	for (uint8_t i = 0; i < MAX_MATERIAL_COUNT; i++)
	{
		DrawMaterialWidgets(p_root, m_materials[i], m_materialNames[i]);
	}

	UpdateMaterialList();
}

void AmberCore::ECS::Components::CMaterialRenderer::OnInspector(AmberUI::WidgetContainer& p_root, const std::vector<ECS::Components::AComponent*>& p_components)
{
	OnInspector(p_root);
}

#include "Amberpch.h"

#include "AmberCore/Resources/Loaders/MaterialLoader.h"

#include "AmberDebug/Logger.h"

AmberCore::Resources::Material* AmberCore::Resources::Loaders::MaterialLoader::Create(const std::string& p_path)
{
	tinyxml2::XMLDocument doc;
	doc.LoadFile(p_path.c_str());
	if (!doc.Error())
	{
		tinyxml2::XMLNode* root = doc.FirstChild();

		Material* material = new Material();

		material->OnDeserialize(doc, root);

		return material;
	}
	else
	{
		return nullptr;
	}
}

void AmberCore::Resources::Loaders::MaterialLoader::Reload(Material& p_material, const std::string& p_path)
{
	tinyxml2::XMLDocument doc;
	doc.LoadFile(p_path.c_str());
	if (!doc.Error())
	{
		tinyxml2::XMLNode* root = doc.FirstChild();
		p_material.OnDeserialize(doc, root);

		AE_LOG_INFO("[MATERIAL] \"" + p_path + "\" Reloaded");
	}
}

void AmberCore::Resources::Loaders::MaterialLoader::Save(Material& p_material, const std::string& p_path)
{
	tinyxml2::XMLDocument doc;
	tinyxml2::XMLNode* node = doc.NewElement("root");
	doc.InsertFirstChild(node);

	p_material.OnSerialize(doc, node);

	if (doc.SaveFile(p_path.c_str()) == tinyxml2::XML_SUCCESS)
	{
		AE_LOG_INFO("[MATERIAL] \"" + p_path + "\": Saved");
	}
	else
	{
		AE_LOG_ERROR("[MATERIAL] \"" + p_path + "\": Failed to save");
	}
}

bool AmberCore::Resources::Loaders::MaterialLoader::Destroy(Material*& p_material)
{
	if (p_material)
	{
		delete p_material;
		p_material = nullptr;

		return true;
	}

	return false;
}

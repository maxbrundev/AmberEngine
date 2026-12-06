#include "Amberpch.h"

#include "AmberCore/ResourceManagement/MaterialManager.h"

#include "AmberCore/Resources/Loaders/MaterialLoader.h"

AmberCore::Resources::Material* AmberCore::ResourceManagement::MaterialManager::CreateResource(const std::string& p_path, bool p_isRealPathRequired)
{
	std::string realPath = GetRealPath(p_path);

	AmberCore::Resources::Material* material = AmberCore::Resources::Loaders::MaterialLoader::Create(p_isRealPathRequired ? realPath : p_path);
	if (material)
	{
		const_cast<std::string&>(material->Path) = p_path; // Force the resource path to match the given path.
	}

	return material;
}

void AmberCore::ResourceManagement::MaterialManager::DestroyResource(AmberCore::Resources::Material* p_resource)
{
	AmberCore::Resources::Loaders::MaterialLoader::Destroy(p_resource);
}

void AmberCore::ResourceManagement::MaterialManager::ReloadResource(AmberCore::Resources::Material* p_resource, const std::string& p_path, bool p_isRealPathRequired)
{
	std::string realPath = GetRealPath(p_path);
	AmberCore::Resources::Loaders::MaterialLoader::Reload(*p_resource, p_isRealPathRequired ? realPath : p_path);
}

#include "Amberpch.h"

#include "AmberTools/Utils/PathParser.h"

std::string AmberTools::Utils::PathParser::MakeWindowsStyle(const std::string& p_path)
{
	std::string result;
	result.resize(p_path.size());

	for (size_t i = 0; i < p_path.size(); ++i)
	{
		result[i] = p_path[i] == '/' ? '\\' : p_path[i];
	}

	return result;
}

std::string AmberTools::Utils::PathParser::MakeNonWindowsStyle(const std::string& p_path)
{
	std::string result;
	result.resize(p_path.size());

	for (size_t i = 0; i < p_path.size(); ++i)
	{
		result[i] = p_path[i] == '\\' ? '/' : p_path[i];
	}

	return result;
}

std::string AmberTools::Utils::PathParser::GetContainingFolder(const std::string& p_path)
{
	std::string result;

	bool extraction = false;

	for (auto it = p_path.rbegin(); it != p_path.rend(); ++it)
	{
		if (extraction)
		{
			result += *it;
		}

		if (!extraction && it != p_path.rbegin() && (*it == '\\' || *it == '/'))
		{
			extraction = true;
		}
	}

	std::reverse(result.begin(), result.end());

	if (!result.empty() && result.back() != '\\')
	{
		result += '\\';
	}

	return result;
}

std::string AmberTools::Utils::PathParser::GetElementName(const std::string& p_path)
{
	std::string result;

	std::string path = p_path;
	if (!path.empty() && path.back() == '\\')
	{
		path.pop_back();
	}

	for (auto it = path.rbegin(); it != path.rend() && *it != '\\' && *it != '/'; ++it)
	{
		result += *it;
	}

	std::reverse(result.begin(), result.end());

	return result;
}

std::string AmberTools::Utils::PathParser::GetExtension(const std::string& p_path)
{
	std::string result;

	for (auto it = p_path.rbegin(); it != p_path.rend() && *it != '.'; ++it)
	{
		result += *it;
	}

	std::reverse(result.begin(), result.end());

	return result;
}

std::string AmberTools::Utils::PathParser::FileTypeToString(EFileType p_fileType)
{
	switch (p_fileType)
	{
	case EFileType::MODEL: return "Model";
	case EFileType::TEXTURE: return "Texture";
	case EFileType::SHADER: return "Shader";
	case EFileType::MATERIAL: return "Material";
	case EFileType::SCENE: return "Scene";
	case EFileType::SOUND: return "Sound";
	case EFileType::SCRIPT: return "Script";
	}

	return "Unknown";
}

AmberTools::Utils::PathParser::EFileType AmberTools::Utils::PathParser::GetFileType(const std::string& p_path)
{
	std::string ext = GetExtension(p_path);
	std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);

	if (ext == "fbx" || ext == "obj" || ext == "gltf")
	{
		return EFileType::MODEL;
	}
	else if (ext == "png" || ext == "jpeg" || ext == "jpg" || ext == "tga")
	{
		return EFileType::TEXTURE;
	}
	else if (ext == "glsl")
	{
		return EFileType::SHADER;
	}
	else if (ext == "abmat")
	{
		return EFileType::MATERIAL;
	}
	else if (ext == "abscene")
	{
		return EFileType::SCENE;
	}
	else if (ext == "wav" || ext == "mp3" || ext == "ogg")
	{
		return EFileType::SOUND;
	}
	else if (ext == "lua")
	{
		return EFileType::SCRIPT;
	}

	return EFileType::UNKNOWN;
}

#include "Amberpch.h"

#include "AmberRendering/Resources/Parsers/AssimpParser.h"

#include "AmberDebug/Logger.h"
#include "AmberRendering/Resources/Loaders/TextureLoader.h"
#include "AmberRendering/Resources/Mesh.h"

// Kept for reference: flips only the bitangents that point against the UVs, instead of negating all of them in ProcessMesh.
//namespace
//{
//	void OrientBitangents(std::vector<AmberRendering::Geometry::Vertex>& p_vertices, const std::vector<uint32_t>& p_indices)
//	{
//		for (size_t i = 0; i + 2 < p_indices.size(); i += 3)
//		{
//			const AmberRendering::Geometry::Vertex& vertex0 = p_vertices[p_indices[i]];
//			const AmberRendering::Geometry::Vertex& vertex1 = p_vertices[p_indices[i + 1]];
//			const AmberRendering::Geometry::Vertex& vertex2 = p_vertices[p_indices[i + 2]];
//
//			const glm::vec3 position0(vertex0.Position[0], vertex0.Position[1], vertex0.Position[2]);
//			const glm::vec3 edge1 = glm::vec3(vertex1.Position[0], vertex1.Position[1], vertex1.Position[2]) - position0;
//			const glm::vec3 edge2 = glm::vec3(vertex2.Position[0], vertex2.Position[1], vertex2.Position[2]) - position0;
//
//			const glm::vec2 texCoords0(vertex0.TexCoords[0], vertex0.TexCoords[1]);
//			const glm::vec2 deltaUV1 = glm::vec2(vertex1.TexCoords[0], vertex1.TexCoords[1]) - texCoords0;
//			const glm::vec2 deltaUV2 = glm::vec2(vertex2.TexCoords[0], vertex2.TexCoords[1]) - texCoords0;
//
//			const float determinant = deltaUV1.x * deltaUV2.y - deltaUV2.x * deltaUV1.y;
//
//			if (determinant != 0.0f)
//			{
//				const glm::vec3 triangleBitangent = (edge2 * deltaUV1.x - edge1 * deltaUV2.x) / determinant;
//
//				for (size_t corner = 0; corner < 3; corner++)
//				{
//					AmberRendering::Geometry::Vertex& vertex = p_vertices[p_indices[i + corner]];
//
//					if (glm::dot(glm::vec3(vertex.Bitangent[0], vertex.Bitangent[1], vertex.Bitangent[2]), triangleBitangent) < 0.0f)
//					{
//						vertex.Bitangent[0] = -vertex.Bitangent[0];
//						vertex.Bitangent[1] = -vertex.Bitangent[1];
//						vertex.Bitangent[2] = -vertex.Bitangent[2];
//					}
//				}
//			}
//		}
//	}
//}

namespace
{
	std::string FindTexture(const aiMaterial* p_material, aiTextureType p_type)
	{
		aiString path;

		if (p_material->GetTexture(p_type, 0, &path) == aiReturn_SUCCESS && path.C_Str()[0] != '\0')
		{
			std::string result = path.C_Str();
			std::replace(result.begin(), result.end(), '/', '\\');

			return result;
		}

		return "";
	}

	void AddTexture(std::vector<std::tuple<AmberRendering::Resources::ETextureType, std::string>>& p_textures, AmberRendering::Resources::ETextureType p_type, const std::string& p_path)
	{
		if (!p_path.empty())
		{
			p_textures.emplace_back(p_type, p_path);
		}
	}
}

bool AmberRendering::Resources::Parsers::AssimpParser::LoadModel(const std::string& p_filePath, std::vector<Mesh*>& p_meshes, std::vector<std::string>& p_materials, EModelParserFlags p_parserFlags)
{
	Assimp::Importer import;

	const aiScene* scene = import.ReadFile(p_filePath, static_cast<unsigned int>(p_parserFlags));

	if (!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE || !scene->mRootNode)
	{
		return false;
	}

	const aiMatrix4x4 identity;

	ProcessNode(&identity, scene->mRootNode, scene, p_meshes);
	ProcessMaterials(scene, p_materials);
	return true;
}

void AmberRendering::Resources::Parsers::AssimpParser::ProcessNode(const aiMatrix4x4* p_transform, const aiNode* p_node, const aiScene* p_scene, std::vector<Mesh*>& p_meshes)
{
	const aiMatrix4x4 nodeTransformation = *p_transform * p_node->mTransformation;

	for (uint32_t i = 0; i < p_node->mNumMeshes; i++)
	{
		const aiMesh* mesh = p_scene->mMeshes[p_node->mMeshes[i]];

		std::vector<AmberRendering::Geometry::Vertex> vertices;
		std::vector<uint32_t> indices;

		ProcessMesh(&nodeTransformation, mesh, p_scene, vertices, indices);

		if (!indices.empty())
		{
			p_meshes.push_back(new Mesh(vertices, indices, mesh->mMaterialIndex));
		}
	}

	for (uint32_t i = 0; i < p_node->mNumChildren; i++)
	{
		ProcessNode(&nodeTransformation, p_node->mChildren[i], p_scene, p_meshes);
	}
}

void AmberRendering::Resources::Parsers::AssimpParser::ProcessMesh(const aiMatrix4x4* p_transform, const aiMesh* p_mesh, const aiScene* p_scene, std::vector<AmberRendering::Geometry::Vertex>& p_outVertices, std::vector<uint32_t>& p_outIndices)
{
	const aiMatrix4x4 meshTransformation = *p_transform;

	const aiMatrix3x3 directionTransformation = aiMatrix3x3(meshTransformation);
	aiMatrix3x3 normalTransformation = directionTransformation;
	normalTransformation.Inverse().Transpose();

	for (uint32_t i = 0; i < p_mesh->mNumVertices; i++)
	{
		const aiVector3D position = meshTransformation * p_mesh->mVertices[i];
		const aiVector3D normal = p_mesh->mNormals ? (normalTransformation * p_mesh->mNormals[i]).NormalizeSafe() : aiVector3D(0.0f, 0.0f, 0.0f);
		const aiVector3D texCoords = p_mesh->mTextureCoords[0] ? p_mesh->mTextureCoords[0][i] : aiVector3D(0.0f, 0.0f, 0.0f);
		const aiVector3D tangent = p_mesh->mTangents ? (directionTransformation * p_mesh->mTangents[i]).NormalizeSafe() : aiVector3D(0.0f, 0.0f, 0.0f);
		const aiVector3D bitangent = p_mesh->mBitangents ? (directionTransformation * p_mesh->mBitangents[i]).NormalizeSafe() : aiVector3D(0.0f, 0.0f, 0.0f);

		p_outVertices.push_back
		(
			{
				position.x,
				position.y,
				position.z,
				texCoords.x,
				texCoords.y,
				normal.x,
				normal.y,
				normal.z,
				tangent.x,
				tangent.y,
				tangent.z,
				// Assimp computes its bitangents pointing down the texture (-V), normal maps need them pointing up (+V).
				-bitangent.x,
				-bitangent.y,
				-bitangent.z
			}
		);
	}

	uint32_t skippedFaceCount = 0;

	for (uint32_t faceID = 0; faceID < p_mesh->mNumFaces; faceID++)
	{
		const aiFace& face = p_mesh->mFaces[faceID];

		if (face.mNumIndices != 3)
		{
			skippedFaceCount++;
			continue;
		}

		p_outIndices.insert(p_outIndices.end(), { face.mIndices[0], face.mIndices[1], face.mIndices[2] });
	}

	if (skippedFaceCount > 0)
	{
		AE_LOG_WARNING("Mesh '" + std::string(p_mesh->mName.C_Str()) + "': " + std::to_string(skippedFaceCount) + " faces are not triangles and were ignored, check that TRIANGULATE is enabled");
	}

	//OrientBitangents(p_outVertices, p_outIndices);
}

void AmberRendering::Resources::Parsers::AssimpParser::ProcessMaterials(const aiScene* p_scene, std::vector<std::string>& p_materials)
{
	for (uint32_t i = 0; i < p_scene->mNumMaterials; i++)
	{
		aiMaterial* material = p_scene->mMaterials[i];
		if (material)
		{
			aiString name;
			aiGetMaterialString(material, AI_MATKEY_NAME, &name);

			std::string materialName = name.C_Str();

			// A material can have no name, the generated material file needs one.
			if (materialName.empty())
			{
				materialName = "Material_" + std::to_string(i);
			}

			p_materials.push_back(materialName);

			std::string diffuseTexturePath = FindTexture(material, aiTextureType_DIFFUSE);

			if (diffuseTexturePath.empty())
			{
				diffuseTexturePath = FindTexture(material, aiTextureType_BASE_COLOR);
			}

			std::string ambientOcclusionTexturePath = FindTexture(material, aiTextureType_AMBIENT_OCCLUSION);

			if (ambientOcclusionTexturePath.empty())
			{
				ambientOcclusionTexturePath = FindTexture(material, aiTextureType_LIGHTMAP);
			}

			AddTexture(TextureData[i], ETextureType::DIFFUSE_MAP, diffuseTexturePath);
			AddTexture(TextureData[i], ETextureType::SPECULAR_MAP, FindTexture(material, aiTextureType_SPECULAR));
			AddTexture(TextureData[i], ETextureType::NORMAL_MAP, FindTexture(material, aiTextureType_NORMALS));
			AddTexture(TextureData[i], ETextureType::MASK_MAP, FindTexture(material, aiTextureType_OPACITY));
			AddTexture(TextureData[i], ETextureType::METALLIC_MAP, FindTexture(material, aiTextureType_METALNESS));
			AddTexture(TextureData[i], ETextureType::ROUGHNESS_MAP, FindTexture(material, aiTextureType_DIFFUSE_ROUGHNESS));
			AddTexture(TextureData[i], ETextureType::AMBIENT_OCCLUSION_MAP, ambientOcclusionTexturePath);
			AddTexture(TextureData[i], ETextureType::EMISSIVE_MAP, FindTexture(material, aiTextureType_EMISSIVE));
		}
	}
}

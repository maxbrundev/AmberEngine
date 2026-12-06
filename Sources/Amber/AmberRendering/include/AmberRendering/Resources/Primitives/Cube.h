#pragma once

namespace AmberRendering::Resources::Primitives
{
	struct Vertex
	{
		Vertex() = default;
		Vertex(glm::vec3 p_position, glm::vec2 p_textureCoord, glm::vec3 p_normals)
		{
			Position = p_position;
			TextureCoord = p_textureCoord;
			Normals = p_normals;
		}

		glm::vec3 Position;
		glm::vec2 TextureCoord;
		glm::vec3 Normals;
	};

	class Cube
	{
	private:
		static std::vector<Vertex> VERTICES;
		static glm::vec3 POSITIONS[8];
		static glm::vec3 NORMALS[6];
		static glm::vec2 TEXTURE_COORDINATES[4];
		static bool INITIALIZED;

	public:
		static void Setup();
		static void InitCubePositions();
		static void InitCubeTextureCoordinates();
		static void InitCubeNormals();
		static void InitCubeVertices();
		static void CreateTriangle(uint8_t p_pos1, uint8_t p_pos2, uint8_t p_pos3, uint8_t p_text1, uint8_t p_text2, uint8_t p_text3, uint8_t p_normals);

		static std::vector<Vertex>& GetVertices();
	};
}

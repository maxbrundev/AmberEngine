#include "Amberpch.h"

#include "AmberRendering/Resources/Primitives/Cube.h"

std::vector<AmberRendering::Resources::Primitives::Vertex> AmberRendering::Resources::Primitives::Cube::m_vertices;
glm::vec3 AmberRendering::Resources::Primitives::Cube::m_positions[8];
glm::vec3 AmberRendering::Resources::Primitives::Cube::m_normals[6];
glm::vec2 AmberRendering::Resources::Primitives::Cube::m_textureCoordinates[4];
bool AmberRendering::Resources::Primitives::Cube::m_initialized = false;

void AmberRendering::Resources::Primitives::Cube::Setup()
{
	if (!m_initialized)
	{
		m_initialized = true;
		InitCubePositions();
		InitCubeNormals();
		InitCubeTextureCoordinates();
		InitCubeVertices();
	}
}

void AmberRendering::Resources::Primitives::Cube::InitCubePositions()
{
	m_positions[0] = glm::vec3(-0.5, +0.5, -0.5);
	m_positions[1] = glm::vec3(-0.5, +0.5, +0.5);
	m_positions[2] = glm::vec3(+0.5, +0.5, +0.5);
	m_positions[3] = glm::vec3(+0.5, +0.5, -0.5);
	m_positions[4] = glm::vec3(-0.5, -0.5, -0.5);
	m_positions[5] = glm::vec3(-0.5, -0.5, +0.5);
	m_positions[6] = glm::vec3(+0.5, -0.5, +0.5);
	m_positions[7] = glm::vec3(+0.5, -0.5, -0.5);
}

void AmberRendering::Resources::Primitives::Cube::InitCubeTextureCoordinates()
{
	m_textureCoordinates[0] = glm::vec2(0, 0);
	m_textureCoordinates[1] = glm::vec2(0, 1);
	m_textureCoordinates[2] = glm::vec2(1, 0);
	m_textureCoordinates[3] = glm::vec2(1, 1);
}

void AmberRendering::Resources::Primitives::Cube::InitCubeNormals()
{
	m_normals[0] = glm::vec3(-1, 0, 0);
	m_normals[1] = glm::vec3(1, 0, 0);
	m_normals[2] = glm::vec3(0, -1, 0);
	m_normals[3] = glm::vec3(0, 1, 0);
	m_normals[4] = glm::vec3(0, 0, -1);
	m_normals[5] = glm::vec3(0, 0, 1);
}

void AmberRendering::Resources::Primitives::Cube::InitCubeVertices()
{
	CreateTriangle(3, 1, 2, 3, 0, 2, 3);
	CreateTriangle(3, 0, 1, 3, 1, 0, 3);

	CreateTriangle(2, 5, 6, 3, 0, 2, 5);
	CreateTriangle(2, 1, 5, 3, 1, 0, 5);

	CreateTriangle(4, 6, 5, 3, 0, 2, 2);
	CreateTriangle(4, 7, 6, 3, 1, 0, 2);

	CreateTriangle(0, 7, 4, 3, 0, 2, 4);
	CreateTriangle(0, 3, 7, 3, 1, 0, 4);

	CreateTriangle(1, 4, 5, 3, 0, 2, 0);
	CreateTriangle(1, 0, 4, 3, 1, 0, 0);

	CreateTriangle(3, 6, 7, 3, 0, 2, 1);
	CreateTriangle(3, 2, 6, 3, 1, 0, 1);
}

void AmberRendering::Resources::Primitives::Cube::CreateTriangle(uint8_t p_pos1, uint8_t p_pos2, uint8_t p_pos3, uint8_t p_text1, uint8_t p_text2, uint8_t p_text3, uint8_t p_normals)
{
	m_vertices.emplace_back(m_positions[p_pos1], m_textureCoordinates[p_text1], m_normals[p_normals]);
	m_vertices.emplace_back(m_positions[p_pos2], m_textureCoordinates[p_text2], m_normals[p_normals]);
	m_vertices.emplace_back(m_positions[p_pos3], m_textureCoordinates[p_text3], m_normals[p_normals]);
}

std::vector<AmberRendering::Resources::Primitives::Vertex>& AmberRendering::Resources::Primitives::Cube::GetVertices()
{
	return m_vertices;
}

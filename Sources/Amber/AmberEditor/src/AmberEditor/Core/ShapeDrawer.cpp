#include "Amberpch.h"

#include "AmberEditor/Core/ShapeDrawer.h"

#include "AmberRendering/Geometry/Vertex.h"
#include "AmberRendering/Resources/Loaders/ShaderLoader.h"
#include "AmberRendering/Resources/Mesh.h"

AmberEditor::Core::ShapeDrawer::ShapeDrawer(AmberRendering::Core::Renderer& p_renderer) :
m_renderer(p_renderer)
{
	std::vector<AmberRendering::Geometry::Vertex> vertices;
	vertices.push_back
	({
		0, 0, 0,
		0, 0,
		0, 0, 0,
		0, 0, 0,
		0, 0, 0
	});
	vertices.push_back
	({
		0, 0, 0,
		0, 0,
		0, 0, 0,
		0, 0, 0,
		0, 0, 0
	});

	m_lineMesh = new AmberRendering::Resources::Mesh(vertices, { 0, 1 }, 0);

	std::string vertexShader = R"(
#version 430 core

uniform vec3 start;
uniform vec3 end;
uniform mat4 viewProjection;

void main()
{
	vec3 position = gl_VertexID == 0 ? start : end;
    gl_Position = viewProjection * vec4(position, 1.0);
}

)";

	std::string fragmentShader = R"(
#version 430 core

uniform vec3 color;

out vec4 FRAGMENT_COLOR;

void main()
{
	FRAGMENT_COLOR = vec4(color, 1.0);
}
)";

	m_lineShader = AmberRendering::Resources::Loaders::ShaderLoader::CreateFromSource(vertexShader, fragmentShader, "Line");
}

AmberEditor::Core::ShapeDrawer::~ShapeDrawer()
{
	AmberRendering::Resources::Loaders::ShaderLoader::Destroy(m_lineShader);

	delete m_lineMesh;
}

void AmberEditor::Core::ShapeDrawer::SetViewProjection(const glm::mat4& p_viewProjection)
{
	m_lineShader->Bind();
	m_lineShader->SetUniformMat4("viewProjection", p_viewProjection);
	m_lineShader->Unbind();
}

void AmberEditor::Core::ShapeDrawer::DrawLine(const glm::vec3& p_start, const glm::vec3& p_end, const glm::vec3& p_color, float p_lineWidth)
{
	m_lineShader->Bind();

	m_lineShader->SetUniformVec3("start", p_start);
	m_lineShader->SetUniformVec3("end", p_end);
	m_lineShader->SetUniformVec3("color", p_color);

	m_renderer.GetDriver().SetRasterizationMode(AmberRendering::Settings::ERasterizationMode::LINE);
	m_renderer.GetDriver().SetRasterizationLinesWidth(p_lineWidth);
	m_renderer.Draw(*m_lineMesh, AmberRendering::Settings::EPrimitiveMode::LINES);
	m_renderer.GetDriver().SetRasterizationLinesWidth(1.0f);
	m_renderer.GetDriver().SetRasterizationMode(AmberRendering::Settings::ERasterizationMode::FILL);

	m_lineShader->Unbind();
}

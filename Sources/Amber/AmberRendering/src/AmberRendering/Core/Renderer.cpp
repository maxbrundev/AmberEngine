#include "Amberpch.h"

#include "AmberRendering/Core/Renderer.h"

#include "AmberRendering/Entities/Camera.h"
#include "AmberRendering/Resources/Model.h"

AmberRendering::Core::Renderer::Renderer(AmberRendering::Context::Driver& p_driver) :
m_driver(p_driver),
m_state(0)
{
}

void AmberRendering::Core::Renderer::SetClearColor(float p_red, float p_green, float p_blue, float p_alpha) const
{
	glClearColor(p_red, p_green, p_blue, p_alpha);
}

void AmberRendering::Core::Renderer::Clear(bool p_colorBuffer, bool p_depthBuffer, bool p_stencilBuffer) const
{
	// Back up the previous OpenGL stencil mask.
	const uint32_t previousStencilMask = static_cast<uint32_t>(m_driver.GetInt(GL_STENCIL_WRITEMASK));

	// Clear the stencil buffer with every bit writable, glClear only clears the bits allowed by the stencil mask.
	m_driver.SetStencilMask(0xFF);

	glClear
	(
		(p_colorBuffer   ? GL_COLOR_BUFFER_BIT   : 0) |
		(p_depthBuffer   ? GL_DEPTH_BUFFER_BIT   : 0) |
		(p_stencilBuffer ? GL_STENCIL_BUFFER_BIT : 0)
	);

	// Restore the previous (backed up) OpenGL stencil mask.
	m_driver.SetStencilMask(previousStencilMask);
}

void AmberRendering::Core::Renderer::Clear(AmberRendering::Entities::Camera& p_camera, bool p_colorBuffer, bool p_depthBuffer, bool p_stencilBuffer) const
{
	// Back up the previous OpenGL clear color.
	GLfloat previousClearColor[4];
	glGetFloatv(GL_COLOR_CLEAR_VALUE, previousClearColor);

	// Clear the screen using the camera clear color.
	const glm::vec3& cameraClearColor = p_camera.GetClearColor();
	SetClearColor(cameraClearColor.x, cameraClearColor.y, cameraClearColor.z, 1.0f);
	Clear(p_colorBuffer, p_depthBuffer, p_stencilBuffer);

	// Restore the previous (backed up) OpenGL clear color.
	SetClearColor(previousClearColor[0], previousClearColor[1], previousClearColor[2], previousClearColor[3]);
}

uint8_t AmberRendering::Core::Renderer::FetchGLState() const
{
	uint8_t result = 0;

	GLboolean cMask[4];
	glGetBooleanv(GL_COLOR_WRITEMASK, cMask);

	if (m_driver.GetBool(GL_DEPTH_WRITEMASK))
	{
		result |= 0b0000'0001;
	}

	if (cMask[0])
	{
		result |= 0b0000'0010;
	}

	if (m_driver.GetCapability(Settings::ERenderingCapability::BLEND))
	{
		result |= 0b0000'0100;
	}

	if (m_driver.GetCapability(Settings::ERenderingCapability::CULL_FACE))
	{
		result |= 0b0000'1000;
	}

	if (m_driver.GetCapability(Settings::ERenderingCapability::DEPTH_TEST))
	{
		result |= 0b0001'0000;
	}

	switch (static_cast<Settings::ECullFace>(m_driver.GetInt(GL_CULL_FACE_MODE)))
	{
	case Settings::ECullFace::BACK:           result |= 0b0010'0000; break;
	case Settings::ECullFace::FRONT:          result |= 0b0100'0000; break;
	case Settings::ECullFace::FRONT_AND_BACK: result |= 0b0110'0000; break;
	}

	if (m_driver.GetInt(GL_BLEND_DST_RGB) == GL_ONE)
	{
		result |= 0b1000'0000;
	}

	return result;
}

void AmberRendering::Core::Renderer::ApplyStateMask(uint8_t p_mask)
{
	if (p_mask != m_state)
	{
		using namespace AmberRendering::Settings;

		if ((p_mask & 0x01) != (m_state & 0x01))
		{
			m_driver.SetDepthWriting(p_mask & 0x01);
		}

		if ((p_mask & 0x02) != (m_state & 0x02))
		{
			m_driver.SetColorWriting(p_mask & 0x02);
		}

		if ((p_mask & 0x04) != (m_state & 0x04))
		{
			m_driver.SetCapability(ERenderingCapability::BLEND, p_mask & 0x04);
		}

		if ((p_mask & 0x08) != (m_state & 0x08))
		{
			m_driver.SetCapability(ERenderingCapability::CULL_FACE, p_mask & 0x8);
		}

		if ((p_mask & 0x10) != (m_state & 0x10))
		{
			m_driver.SetCapability(ERenderingCapability::DEPTH_TEST, p_mask & 0x10);
		}

		if ((p_mask & 0x08) && ((p_mask & 0x20) != (m_state & 0x20) || (p_mask & 0x40) != (m_state & 0x40)))
		{
			const int backBit  = p_mask & 0x20;
			const int frontBit = p_mask & 0x40;
			m_driver.SetCullFace(backBit && frontBit ? ECullFace::FRONT_AND_BACK : (backBit ? ECullFace::BACK : ECullFace::FRONT));
		}

		if ((p_mask & 0x80) != (m_state & 0x80))
		{
			m_driver.SetAdditiveBlending(p_mask & 0x80);
		}

		m_state = p_mask;
	}
}

void AmberRendering::Core::Renderer::SetState(uint8_t p_state)
{
	m_state = p_state;
}

void AmberRendering::Core::Renderer::SetViewport(uint32_t p_x, uint32_t p_y, uint32_t p_width, uint32_t p_height) const
{
	glViewport(p_x, p_y, p_width, p_height);
}

std::vector<AmberRendering::Resources::Mesh*> AmberRendering::Core::Renderer::GetMeshesInFrustum
(
	const AmberRendering::Resources::Model& p_model,
	const AmberRendering::Settings::EFrustumBehavior p_frustumBehavior,
	const AmberRendering::Settings::EFrustumBounding p_boundingMode,
	const AmberRendering::Geometry::BoundingSphere& p_modelCustomBoundingSphere,
	const AmberMaths::Transform& p_modelTransform,
	const AmberRendering::Data::Frustum& p_frustum,
	AmberRendering::Settings::ECullingOptions p_cullingOptions
)
{
	const bool frustumPerModel = AmberRendering::Settings::IsFlagSet(Settings::ECullingOptions::FRUSTUM_PER_MODEL, p_cullingOptions);

	const AmberRendering::Geometry::BoundingSphere& modelBoundingSphere = p_frustumBehavior == Settings::EFrustumBehavior::CULL_CUSTOM ? p_modelCustomBoundingSphere : p_model.GetBoundingSphere();

	bool isModelInFrustum = false;

	if (frustumPerModel)
	{
		if (p_boundingMode == Settings::EFrustumBounding::SPHERE || p_frustumBehavior == Settings::EFrustumBehavior::CULL_CUSTOM)
		{
			isModelInFrustum = p_frustum.BoundingSphereInFrustum(modelBoundingSphere, p_modelTransform);
		}
		else
		{
			isModelInFrustum = p_boundingMode == Settings::EFrustumBounding::AABB ? p_frustum.AlignedBoundingBoxInFrustum(p_model.GetBoundingBox(), p_modelTransform) : p_frustum.OrientedBoundingBoxInFrustum(p_model.GetBoundingBox(), p_modelTransform);
		}
	}

	if (!frustumPerModel || isModelInFrustum)
	{
		std::vector<AmberRendering::Resources::Mesh*> result;

		const bool frustumPerMesh = AmberRendering::Settings::IsFlagSet(Settings::ECullingOptions::FRUSTUM_PER_MESH, p_cullingOptions);

		const std::vector<Resources::Mesh*>& meshes = p_model.GetMeshes();

		for (Resources::Mesh* mesh : meshes)
		{
			bool isMeshInFrustum = false;

			if (meshes.size() != 1 && frustumPerMesh)
			{
				switch (p_boundingMode)
				{
				case Settings::EFrustumBounding::SPHERE:
					isMeshInFrustum = p_frustum.BoundingSphereInFrustum(mesh->GetBoundingSphere(), p_modelTransform);
					break;
				case Settings::EFrustumBounding::AABB:
					isMeshInFrustum = p_frustum.AlignedBoundingBoxInFrustum(mesh->GetBoundingBox(), p_modelTransform);
					break;
				case Settings::EFrustumBounding::OBB:
					isMeshInFrustum = p_frustum.OrientedBoundingBoxInFrustum(mesh->GetBoundingBox(), p_modelTransform);
					break;
				}
			}

			if (meshes.size() == 1 || !frustumPerMesh || isMeshInFrustum)
			{
				result.push_back(mesh);
			}
		}

		return result;
	}

	return {};
}

void AmberRendering::Core::Renderer::ClearFrameInfo()
{
	m_frameInfo.BatchCount    = 0;
	m_frameInfo.InstanceCount = 0;
	m_frameInfo.PolyCount     = 0;
	m_frameInfo.VertexCount   = 0;
}

const AmberRendering::Core::Renderer::FrameInfo& AmberRendering::Core::Renderer::GetFrameInfo() const
{
	return m_frameInfo;
}

void AmberRendering::Core::Renderer::Draw(AmberRendering::Resources::IMesh& p_mesh, Settings::EPrimitiveMode p_primitiveMode, uint32_t p_instances)
{
	if (p_instances > 0)
	{
		++m_frameInfo.BatchCount;
		m_frameInfo.InstanceCount += p_instances;
		m_frameInfo.PolyCount     += p_mesh.GetIndexCount() / 3 * p_instances;
		m_frameInfo.VertexCount   += p_mesh.GetVertexCount() * p_instances;

		p_mesh.Bind();

		if (p_mesh.GetIndexCount() > 0)
		{
			if (p_instances == 1)
			{
				glDrawElements(static_cast<GLenum>(p_primitiveMode), p_mesh.GetIndexCount(), GL_UNSIGNED_INT, nullptr);
			}
			else
			{
				glDrawElementsInstanced(static_cast<GLenum>(p_primitiveMode), p_mesh.GetIndexCount(), GL_UNSIGNED_INT, nullptr, p_instances);
			}
		}
		else
		{
			if (p_instances == 1)
			{
				glDrawArrays(static_cast<GLenum>(p_primitiveMode), 0, p_mesh.GetVertexCount());
			}
			else
			{
				glDrawArraysInstanced(static_cast<GLenum>(p_primitiveMode), 0, p_mesh.GetVertexCount(), p_instances);
			}
		}

		p_mesh.Unbind();
	}
}

AmberRendering::Context::Driver& AmberRendering::Core::Renderer::GetDriver() const
{
	return m_driver;
}

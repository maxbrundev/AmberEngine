#include "Amberpch.h"

#include "AmberEditor/Core/EditorRenderer.h"

#include "AmberCore/ECS/Actor.h"
#include "AmberCore/ECS/Components/CLight.h"
#include "AmberCore/ECS/Components/CMaterialRenderer.h"
#include "AmberCore/ECS/Components/CModelRenderer.h"
#include "AmberCore/ECS/Components/CPhysicalBox.h"
#include "AmberCore/ECS/Components/CPhysicalCapsule.h"
#include "AmberCore/ECS/Components/CPhysicalObject.h"
#include "AmberCore/ECS/Components/CPhysicalSphere.h"
#include "AmberCore/ResourceManagement/ShaderManager.h"
#include "AmberCore/SceneSystem/Scene.h"
#include "AmberEditor/Core/EditorAction.h"
#include "AmberEditor/Core/ShapeDrawer.h"
#include "AmberEditor/Panels/GameView.h"
#include "AmberEditor/Panels/SceneView.h"
#include "AmberEditor/Settings/EditorSettings.h"
#include "AmberTools/Analytics/Profiling/Profiler.h"
#include "AmberTools/Analytics/Profiling/ProfilerSpy.h"

const glm::vec3 LIGHT_VOLUME_COLOR = { 1.0f, 1.0f, 0.0f };
const glm::vec3 FRUSTUM_COLOR = { 1.0f, 1.0f, 1.0f };
const glm::vec3 DEBUG_BOUNDS_COLOR = { 1.0f, 0.0f, 0.0f };

AmberEditor::Core::EditorRenderer::EditorRenderer(Context& p_context) :
m_context(p_context)
{
	m_context.Driver->SetCapability(AmberRendering::Settings::ERenderingCapability::STENCIL_TEST, true);
	m_context.Driver->SetStencilOperations(AmberRendering::Settings::EOperation::KEEP, AmberRendering::Settings::EOperation::KEEP, AmberRendering::Settings::EOperation::REPLACE);
	m_context.Driver->SetStencilAlgorithm(AmberRendering::Settings::EComparisonAlgorithm::ALWAYS, 1, 0xFF);
	m_context.Driver->SetStencilMask(0x00);

	InitMaterials();

	m_context.Renderer->RegisterModelMatrixSender([this](const glm::mat4& p_modelMatrix)
	{
		m_context.EngineUBO->SetSubData(p_modelMatrix, 0);
	});

	m_context.Renderer->RegisterUserMatrixSender([this](const glm::mat4& p_userMatrix)
	{
		m_context.EngineUBO->SetSubData
		(
			p_userMatrix,

			// UBO layout offset.
			sizeof(glm::mat4) +
			sizeof(glm::mat4) +
			sizeof(glm::mat4) +
			sizeof(glm::vec3) +
			sizeof(float)
		);
	});
}

void AmberEditor::Core::EditorRenderer::InitMaterials()
{
	m_defaultMaterial.SetShader(m_context.ShaderManager[":Shaders\\Standard.glsl"]);
	m_defaultMaterial.SetUniform("u_Diffuse", glm::vec4(1.f, 1.f, 1.f, 1.f));
	m_defaultMaterial.SetUniform("u_Shininess", 100.0f);
	m_defaultMaterial.SetUniform<AmberRendering::Resources::Texture*>("u_DiffuseMap", nullptr);

	m_emptyMaterial.SetShader(m_context.ShaderManager[":Shaders\\Unlit.glsl"]);
	m_emptyMaterial.SetUniform("u_Diffuse", glm::vec4(1.f, 0.f, 1.f, 1.0f));
	m_emptyMaterial.SetUniform<AmberRendering::Resources::Texture*>("u_DiffuseMap", nullptr);

	m_gridMaterial.SetShader(m_context.EditorResources->GetShader("Grid"));
	m_gridMaterial.SetBlendable(true);
	m_gridMaterial.SetBackFaceCulling(false);
	m_gridMaterial.SetDepthTest(false);

	m_cameraMaterial.SetShader(m_context.ShaderManager[":Shaders\\Lambert.glsl"]);
	m_cameraMaterial.SetUniform("u_Diffuse", glm::vec4(0.0f, 0.3f, 0.7f, 1.0f));
	m_cameraMaterial.SetUniform<AmberRendering::Resources::Texture*>("u_DiffuseMap", nullptr);

	m_lightMaterial.SetShader(m_context.EditorResources->GetShader("Billboard"));
	m_lightMaterial.SetUniform("u_Diffuse", glm::vec4(1.f, 1.f, 0.5f, 0.5f));
	m_lightMaterial.SetBackFaceCulling(false);
	m_lightMaterial.SetBlendable(true);
	m_lightMaterial.SetDepthTest(false);

	m_textureMaterial.SetShader(m_context.ShaderManager[":Shaders\\Unlit.glsl"]);
	m_textureMaterial.SetUniform("u_Diffuse", glm::vec4(1.f, 1.f, 1.f, 1.f));
	m_textureMaterial.SetBackFaceCulling(false);
	m_textureMaterial.SetBlendable(true);
	m_textureMaterial.SetUniform<AmberRendering::Resources::Texture*>("u_DiffuseMap", nullptr);

	m_outlineMaterial.SetShader(m_context.ShaderManager[":Shaders\\Unlit.glsl"]);
	m_outlineMaterial.SetUniform<AmberRendering::Resources::Texture*>("u_DiffuseMap", nullptr);
	m_outlineMaterial.SetDepthTest(false);

	m_stencilFillMaterial.SetShader(m_context.ShaderManager[":Shaders\\Unlit.glsl"]);
	m_stencilFillMaterial.SetBackFaceCulling(true);
	m_stencilFillMaterial.SetDepthTest(false);
	m_stencilFillMaterial.SetColorWriting(false);
	m_stencilFillMaterial.SetUniform<AmberRendering::Resources::Texture*>("u_DiffuseMap", nullptr);

	m_actorPickingMaterial.SetShader(m_context.ShaderManager[":Shaders\\Unlit.glsl"]);
	m_actorPickingMaterial.SetUniform("u_Diffuse", glm::vec4(1.f, 1.f, 1.f, 1.0f));
	m_actorPickingMaterial.SetUniform<AmberRendering::Resources::Texture*>("u_DiffuseMap", nullptr);
	m_actorPickingMaterial.SetFrontFaceCulling(false);
	m_actorPickingMaterial.SetBackFaceCulling(false);

	m_gizmoArrowMaterial.SetShader(m_context.EditorResources->GetShader("Gizmo"));
	m_gizmoArrowMaterial.SetGPUInstances(3);
	m_gizmoArrowMaterial.SetUniform("u_IsBall", false);
	m_gizmoArrowMaterial.SetUniform("u_IsPickable", false);

	m_gizmoBallMaterial.SetShader(m_context.EditorResources->GetShader("Gizmo"));
	m_gizmoBallMaterial.SetUniform("u_IsBall", true);
	m_gizmoBallMaterial.SetUniform("u_IsPickable", false);

	m_gizmoPickingMaterial.SetShader(m_context.EditorResources->GetShader("Gizmo"));
	m_gizmoPickingMaterial.SetGPUInstances(3);
	m_gizmoPickingMaterial.SetUniform("u_IsBall", false);
	m_gizmoPickingMaterial.SetUniform("u_IsPickable", true);
}

void AmberEditor::Core::EditorRenderer::PreparePickingMaterial(AmberCore::ECS::Actor& p_actor, AmberCore::Resources::Material& p_material)
{
	uint32_t actorID = static_cast<uint32_t>(p_actor.GetID());

	auto bytes = reinterpret_cast<uint8_t*>(&actorID);
	auto color = glm::vec4{ bytes[0] / 255.0f, bytes[1] / 255.0f, bytes[2] / 255.0f, 1.0f };

	p_material.SetUniform("u_Diffuse", color);
}

void AmberEditor::Core::EditorRenderer::RenderSceneForActorPicking(const AmberCore::ECS::Actor* p_actorToIgnore)
{
	AmberCore::SceneSystem::Scene& scene = *m_context.SceneManager.GetCurrentScene();

	// Render the models.
	for (AmberCore::ECS::Components::CModelRenderer* modelRenderer : scene.GetFastAccessComponents().ModelRenderers)
	{
		AmberCore::ECS::Actor& actor = modelRenderer->Owner;

		if (actor.IsActive())
		{
			if (p_actorToIgnore != nullptr)
			{
				if (actor.GetID() == p_actorToIgnore->GetID() || actor.IsDescendantOf(p_actorToIgnore))
				{
					continue;
				}
			}

			if (AmberRendering::Resources::Model* model = modelRenderer->GetModel())
			{
				if (auto materialRenderer = modelRenderer->Owner.GetComponent<AmberCore::ECS::Components::CMaterialRenderer>())
				{
					const AmberCore::ECS::Components::CMaterialRenderer::MaterialList& materials = materialRenderer->GetMaterials();
					const glm::mat4& modelMatrix = actor.Transform.GetWorldMatrix();

					PreparePickingMaterial(actor, m_actorPickingMaterial);

					for (AmberRendering::Resources::Mesh* mesh : model->GetMeshes())
					{
						AmberCore::Resources::Material* material = nullptr;

						if (mesh->GetMaterialIndex() < MAX_MATERIAL_COUNT)
						{
							material = materials.at(mesh->GetMaterialIndex());
							if (!material || !material->GetShader())
							{
								material = &m_emptyMaterial;
							}
						}

						if (material)
						{
							m_actorPickingMaterial.SetBackFaceCulling(material->HasBackFaceCulling());
							m_actorPickingMaterial.SetFrontFaceCulling(material->HasFrontFaceCulling());
							m_actorPickingMaterial.SetColorWriting(material->HasColorWriting());
							m_actorPickingMaterial.SetDepthTest(material->HasDepthTest());
							m_actorPickingMaterial.SetDepthWriting(material->HasDepthWriting());

							m_context.Renderer->DrawMesh(*mesh, m_actorPickingMaterial, &modelMatrix);
						}
					}
				}
			}
		}
	}

	for (AmberCore::ECS::Components::CCamera* camera : m_context.SceneManager.GetCurrentScene()->GetFastAccessComponents().Cameras)
	{
		AmberCore::ECS::Actor& actor = camera->Owner;

		if (actor.IsActive())
		{
			PreparePickingMaterial(actor, m_actorPickingMaterial);
			AmberRendering::Resources::Model& model = *m_context.EditorResources->GetModel("Camera");
			glm::mat4 modelMatrix = CalculateCameraModelMatrix(actor);

			m_context.Renderer->DrawModelWithSingleMaterial(model, m_actorPickingMaterial, &modelMatrix);
		}
	}

	if (Settings::EditorSettings::LIGHT_BILLBOARD_SCALE > 0.001f)
	{
		m_context.Renderer->Clear(false, true, false);

		m_lightMaterial.SetDepthTest(true);
		m_lightMaterial.SetUniform<float>("u_Scale", Settings::EditorSettings::LIGHT_BILLBOARD_SCALE * 0.1f);
		m_lightMaterial.SetUniform<AmberRendering::Resources::Texture*>("u_DiffuseMap", nullptr);

		for (AmberCore::ECS::Components::CLight* light : m_context.SceneManager.GetCurrentScene()->GetFastAccessComponents().Lights)
		{
			AmberCore::ECS::Actor& actor = light->Owner;

			if (actor.IsActive())
			{
				PreparePickingMaterial(actor, m_lightMaterial);
				AmberRendering::Resources::Model& model = *m_context.EditorResources->GetModel("Vertical_Plane");
				glm::mat4 modelMatrix = glm::translate(glm::mat4(1.0f), actor.Transform.GetWorldPosition());
				m_context.Renderer->DrawModelWithSingleMaterial(model, m_lightMaterial, &modelMatrix);
			}
		}
	}
}

void AmberEditor::Core::EditorRenderer::RenderScene(const glm::vec3& p_cameraPosition, const AmberRendering::Entities::Camera& p_camera, const AmberRendering::Data::Frustum* p_customFrustum)
{
	m_context.LightSSBO->Bind(0);
	m_context.Renderer->RenderScene(*m_context.SceneManager.GetCurrentScene(), p_cameraPosition, p_camera, p_customFrustum, &m_emptyMaterial);
	m_context.LightSSBO->Unbind();
}

void AmberEditor::Core::EditorRenderer::RenderUI() const
{
	m_context.UIManager->Render();
}

void AmberEditor::Core::EditorRenderer::RenderCameras()
{
	for (AmberCore::ECS::Components::CCamera* camera : m_context.SceneManager.GetCurrentScene()->GetFastAccessComponents().Cameras)
	{
		AmberCore::ECS::Actor& actor = camera->Owner;

		if (actor.IsActive())
		{
			AmberRendering::Resources::Model& model = *m_context.EditorResources->GetModel("Camera");
			glm::mat4 modelMatrix = CalculateCameraModelMatrix(actor);

			m_context.Renderer->DrawModelWithSingleMaterial(model, m_cameraMaterial, &modelMatrix);
		}
	}
}

void AmberEditor::Core::EditorRenderer::RenderLights()
{
	m_lightMaterial.SetDepthTest(false);
	m_lightMaterial.SetUniform<float>("u_Scale", Settings::EditorSettings::LIGHT_BILLBOARD_SCALE * 0.1f);

	for (AmberCore::ECS::Components::CLight* light : m_context.SceneManager.GetCurrentScene()->GetFastAccessComponents().Lights)
	{
		AmberCore::ECS::Actor& actor = light->Owner;

		if (actor.IsActive())
		{
			AmberRendering::Resources::Model& model = *m_context.EditorResources->GetModel("Vertical_Plane");
			glm::mat4 modelMatrix = glm::translate(glm::mat4(1.0f), actor.Transform.GetWorldPosition());

			AmberRendering::Resources::Texture* texture = nullptr;

			switch (static_cast<AmberRendering::Settings::ELightType>(static_cast<int>(light->GetData().Type)))
			{
			case AmberRendering::Settings::ELightType::POINT:
				texture = m_context.EditorResources->GetTexture("Bill_Point_Light");
				break;
			case AmberRendering::Settings::ELightType::SPOT:
				texture = m_context.EditorResources->GetTexture("Bill_Spot_Light");
				break;
			case AmberRendering::Settings::ELightType::DIRECTIONAL:
				texture = m_context.EditorResources->GetTexture("Bill_Directional_Light");
				break;
			case AmberRendering::Settings::ELightType::AMBIENT_BOX:
				texture = m_context.EditorResources->GetTexture("Bill_Ambient_Box_Light");
				break;
			case AmberRendering::Settings::ELightType::AMBIENT_SPHERE:
				texture = m_context.EditorResources->GetTexture("Bill_Ambient_Sphere_Light");
				break;
			}

			const AmberRendering::Data::Color& lightColor = light->GetColor();
			m_lightMaterial.SetUniform<AmberRendering::Resources::Texture*>("u_DiffuseMap", texture);
			m_lightMaterial.SetUniform("u_Diffuse", glm::vec4(lightColor.r, lightColor.g, lightColor.b, 0.75f));
			m_context.Renderer->DrawModelWithSingleMaterial(model, m_lightMaterial, &modelMatrix);
		}
	}
}

void AmberEditor::Core::EditorRenderer::RenderGrid(const glm::vec3& p_viewPos, const glm::vec3& p_color, float p_div, float p_bias, float p_lineWidth, float p_majorLineWidth)
{
	constexpr float gridSize = 5000.0f;

	glm::mat4 model = glm::translate(glm::mat4(1.0f), { p_viewPos.x, 0.0f, p_viewPos.z }) * glm::scale(glm::mat4(1.0f), { gridSize * 2.0f, 1.f, gridSize * 2.0f });
	m_gridMaterial.SetUniform("u_Color", p_color);
	m_gridMaterial.SetUniform("GridDiv", p_div);
	m_gridMaterial.SetUniform("GridBias", p_bias);
	m_gridMaterial.SetUniform("LineWidth", p_lineWidth);
	m_gridMaterial.SetUniform("MajorLineWidth", p_majorLineWidth);
	m_context.Renderer->DrawModelWithSingleMaterial(*m_context.EditorResources->GetModel("Plane"), m_gridMaterial, &model);
}

void AmberEditor::Core::EditorRenderer::UpdateLights(AmberCore::SceneSystem::Scene& p_scene) const
{
	PROFILER_SPY("Light SSBO Update");

	std::vector<glm::mat4> lightMatrices = m_context.Renderer->FindLightMatrices(p_scene);
	m_context.LightSSBO->SendBlocks<glm::mat4>(lightMatrices.data(), lightMatrices.size() * sizeof(glm::mat4));
}

void AmberEditor::Core::EditorRenderer::UpdateLightsInFrustum(AmberCore::SceneSystem::Scene& p_scene, const AmberRendering::Data::Frustum& p_frustum) const
{
	PROFILER_SPY("Light SSBO Update (Frustum culled)");

	std::vector<glm::mat4> lightMatrices = m_context.Renderer->FindLightMatricesInFrustum(p_scene, p_frustum);
	m_context.LightSSBO->SendBlocks<glm::mat4>(lightMatrices.data(), lightMatrices.size() * sizeof(glm::mat4));
}

void DrawFrustumLines(AmberEditor::Core::ShapeDrawer& p_drawer, const glm::vec3& p_position, const glm::vec3& p_forward, float p_near, const float p_far, const glm::vec3& p_a, const glm::vec3& p_b, const glm::vec3& p_c, const glm::vec3& p_d, const glm::vec3& p_e, const glm::vec3& p_f, const glm::vec3& p_g, const glm::vec3& p_h)
{
	auto draw = [&](const glm::vec3& p_start, const glm::vec3& p_end, const float p_planeDistance)
	{
		glm::vec3 offset = p_position + p_forward * p_planeDistance;
		glm::vec3 start = offset + p_start;
		glm::vec3 end = offset + p_end;
		p_drawer.DrawLine(start, end, FRUSTUM_COLOR);
	};

	// Near plane.
	draw(p_a, p_b, p_near);
	draw(p_b, p_d, p_near);
	draw(p_d, p_c, p_near);
	draw(p_c, p_a, p_near);

	// Far plane.
	draw(p_e, p_f, p_far);
	draw(p_f, p_h, p_far);
	draw(p_h, p_g, p_far);
	draw(p_g, p_e, p_far);

	// Lines between the near and far planes.
	draw(p_a + p_forward * p_near, p_e + p_forward * p_far, 0);
	draw(p_b + p_forward * p_near, p_f + p_forward * p_far, 0);
	draw(p_c + p_forward * p_near, p_g + p_forward * p_far, 0);
	draw(p_d + p_forward * p_near, p_h + p_forward * p_far, 0);
}

void AmberEditor::Core::EditorRenderer::RenderCameraPerspectiveFrustum(std::pair<uint16_t, uint16_t>& p_size,
	AmberCore::ECS::Components::CCamera& p_camera)
{
	const AmberCore::ECS::Actor& owner = p_camera.Owner;
	AmberRendering::Entities::Camera& camera = p_camera.GetCamera();

	const glm::vec3& cameraPos = owner.Transform.GetWorldPosition();
	const glm::quat& cameraRotation = owner.Transform.GetWorldRotation();
	const glm::vec3& cameraForward = owner.Transform.GetWorldForward();

	camera.ComputeMatrices(p_size.first, p_size.second, cameraPos, cameraRotation);
	const glm::mat4 proj = glm::transpose(camera.GetProjectionMatrix());
	const float nearr = camera.GetNear();
	const float farr = camera.GetFar();

	float nLeft = nearr * (proj[2][0] - 1.0f) / proj[0][0];
	float nRight = nearr * (1.0f + proj[2][0]) / proj[0][0];
	float nTop = nearr * (1.0f + proj[2][1]) / proj[1][1];
	float nBottom = nearr * (proj[2][1] - 1.0f) / proj[1][1];

	float fLeft = farr * (proj[2][0] - 1.0f) / proj[0][0];
	float fRight = farr * (1.0f + proj[2][0]) / proj[0][0];
	float fTop = farr * (1.0f + proj[2][1]) / proj[1][1];
	float fBottom = farr * (proj[2][1] - 1.0f) / proj[1][1];

	glm::vec3 a = cameraRotation * glm::vec3{ nLeft, nTop, 0 };
	glm::vec3 b = cameraRotation * glm::vec3{ nRight, nTop, 0 };
	glm::vec3 c = cameraRotation * glm::vec3{ nLeft, nBottom, 0 };
	glm::vec3 d = cameraRotation * glm::vec3{ nRight, nBottom, 0 };
	glm::vec3 e = cameraRotation * glm::vec3{ fLeft, fTop, 0 };
	glm::vec3 f = cameraRotation * glm::vec3{ fRight, fTop, 0 };
	glm::vec3 g = cameraRotation * glm::vec3{ fLeft, fBottom, 0 };
	glm::vec3 h = cameraRotation * glm::vec3{ fRight, fBottom, 0 };

	DrawFrustumLines(*m_context.ShapeDrawer, cameraPos, cameraForward, nearr, farr, a, b, c, d, e, f, g, h);
}

void AmberEditor::Core::EditorRenderer::RenderCameraOrthographicFrustum(std::pair<uint16_t, uint16_t>& p_size,
	AmberCore::ECS::Components::CCamera& p_camera)
{
	AmberCore::ECS::Actor& owner = p_camera.Owner;
	AmberRendering::Entities::Camera& camera = p_camera.GetCamera();
	const float ratio = p_size.first / static_cast<float>(p_size.second);

	const glm::vec3& cameraPos = owner.Transform.GetWorldPosition();
	const glm::quat& cameraRotation = owner.Transform.GetWorldRotation();
	const glm::vec3& cameraForward = owner.Transform.GetWorldForward();

	const float nearr = camera.GetNear();
	const float farr = camera.GetFar();
	const float size = p_camera.GetSize();

	const float right = ratio * size;
	const float left = -right;
	const float top = size;
	const float bottom = -top;

	const glm::vec3 a = cameraRotation * glm::vec3{ left, top, 0 };
	const glm::vec3 b = cameraRotation * glm::vec3{ right, top, 0 };
	const glm::vec3 c = cameraRotation * glm::vec3{ left, bottom, 0 };
	const glm::vec3 d = cameraRotation * glm::vec3{ right, bottom, 0 };

	DrawFrustumLines(*m_context.ShapeDrawer, cameraPos, cameraForward, nearr, farr, a, b, c, d, a, b, c, d);
}

void AmberEditor::Core::EditorRenderer::RenderCameraFrustum(AmberCore::ECS::Components::CCamera& p_camera)
{
	auto& gameView = EDITOR_PANEL(AmberEditor::Panels::GameView, "Game View");
	std::pair<uint16_t, uint16_t> gameViewSize = gameView.GetSafeSize();

	if (gameViewSize.first == 0 || gameViewSize.second == 0)
	{
		gameViewSize = { 16, 9 };
	}

	switch (p_camera.GetProjectionMode())
	{
	case AmberRendering::Settings::EProjectionMode::ORTHOGRAPHIC:
		RenderCameraOrthographicFrustum(gameViewSize, p_camera);
		break;

	case AmberRendering::Settings::EProjectionMode::PERSPECTIVE:
		RenderCameraPerspectiveFrustum(gameViewSize, p_camera);
		break;
	}
}

void AmberEditor::Core::EditorRenderer::RenderAmbientBoxVolume(AmberCore::ECS::Components::CAmbientBoxLight& p_ambientBoxLight)
{
	bool depthTestBackup = m_context.Renderer->GetDriver().GetCapability(AmberRendering::Settings::ERenderingCapability::DEPTH_TEST);
	m_context.Renderer->GetDriver().SetCapability(AmberRendering::Settings::ERenderingCapability::DEPTH_TEST, false);

	const AmberRendering::Entities::Light& lightData = p_ambientBoxLight.GetData();

	glm::vec3 center = p_ambientBoxLight.Owner.Transform.GetWorldPosition();
	glm::quat rotation = p_ambientBoxLight.Owner.Transform.GetWorldRotation();
	glm::vec3 size = { lightData.Constant * 2.0f, lightData.Linear * 2.0f, lightData.Quadratic * 2.0f };
	glm::vec3 halfSize = size * 0.5f;

	m_context.ShapeDrawer->DrawLine(center + rotation * glm::vec3{ -halfSize.x, -halfSize.y, -halfSize.z }, center + rotation * glm::vec3{ -halfSize.x, -halfSize.y, +halfSize.z }, LIGHT_VOLUME_COLOR, 1.f);
	m_context.ShapeDrawer->DrawLine(center + rotation * glm::vec3{ -halfSize.x, halfSize.y, -halfSize.z }, center + rotation * glm::vec3{ -halfSize.x, +halfSize.y, +halfSize.z }, LIGHT_VOLUME_COLOR, 1.f);
	m_context.ShapeDrawer->DrawLine(center + rotation * glm::vec3{ -halfSize.x, -halfSize.y, -halfSize.z }, center + rotation * glm::vec3{ -halfSize.x, +halfSize.y, -halfSize.z }, LIGHT_VOLUME_COLOR, 1.f);
	m_context.ShapeDrawer->DrawLine(center + rotation * glm::vec3{ -halfSize.x, -halfSize.y, +halfSize.z }, center + rotation * glm::vec3{ -halfSize.x, +halfSize.y, +halfSize.z }, LIGHT_VOLUME_COLOR, 1.f);
	m_context.ShapeDrawer->DrawLine(center + rotation * glm::vec3{ +halfSize.x, -halfSize.y, -halfSize.z }, center + rotation * glm::vec3{ +halfSize.x, -halfSize.y, +halfSize.z }, LIGHT_VOLUME_COLOR, 1.f);
	m_context.ShapeDrawer->DrawLine(center + rotation * glm::vec3{ +halfSize.x, halfSize.y, -halfSize.z }, center + rotation * glm::vec3{ +halfSize.x, +halfSize.y, +halfSize.z }, LIGHT_VOLUME_COLOR, 1.f);
	m_context.ShapeDrawer->DrawLine(center + rotation * glm::vec3{ +halfSize.x, -halfSize.y, -halfSize.z }, center + rotation * glm::vec3{ +halfSize.x, +halfSize.y, -halfSize.z }, LIGHT_VOLUME_COLOR, 1.f);
	m_context.ShapeDrawer->DrawLine(center + rotation * glm::vec3{ +halfSize.x, -halfSize.y, +halfSize.z }, center + rotation * glm::vec3{ +halfSize.x, +halfSize.y, +halfSize.z }, LIGHT_VOLUME_COLOR, 1.f);
	m_context.ShapeDrawer->DrawLine(center + rotation * glm::vec3{ -halfSize.x, -halfSize.y, -halfSize.z }, center + rotation * glm::vec3{ +halfSize.x, -halfSize.y, -halfSize.z }, LIGHT_VOLUME_COLOR, 1.f);
	m_context.ShapeDrawer->DrawLine(center + rotation * glm::vec3{ -halfSize.x, +halfSize.y, -halfSize.z }, center + rotation * glm::vec3{ +halfSize.x, +halfSize.y, -halfSize.z }, LIGHT_VOLUME_COLOR, 1.f);
	m_context.ShapeDrawer->DrawLine(center + rotation * glm::vec3{ -halfSize.x, -halfSize.y, +halfSize.z }, center + rotation * glm::vec3{ +halfSize.x, -halfSize.y, +halfSize.z }, LIGHT_VOLUME_COLOR, 1.f);
	m_context.ShapeDrawer->DrawLine(center + rotation * glm::vec3{ -halfSize.x, +halfSize.y, +halfSize.z }, center + rotation * glm::vec3{ +halfSize.x, +halfSize.y, +halfSize.z }, LIGHT_VOLUME_COLOR, 1.f);

	m_context.Renderer->GetDriver().SetCapability(AmberRendering::Settings::ERenderingCapability::DEPTH_TEST, depthTestBackup);
}

void AmberEditor::Core::EditorRenderer::RenderAmbientSphereVolume(
	AmberCore::ECS::Components::CAmbientSphereLight& p_ambientSphereLight)
{
	bool depthTestBackup = m_context.Driver->GetCapability(AmberRendering::Settings::ERenderingCapability::DEPTH_TEST);
	m_context.Driver->SetCapability(AmberRendering::Settings::ERenderingCapability::DEPTH_TEST, false);

	AmberRendering::Entities::Light& data = p_ambientSphereLight.GetData();

	glm::quat rotation = p_ambientSphereLight.Owner.Transform.GetWorldRotation();
	glm::vec3 center = p_ambientSphereLight.Owner.Transform.GetWorldPosition();
	float radius = data.Constant;

	for (float i = 0; i <= 360.0f; i += 10.0f)
	{
		m_context.ShapeDrawer->DrawLine(center + rotation * (glm::vec3{ cos(i * (3.14f / 180.0f)), sin(i * (3.14f / 180.0f)), 0.f } * radius), center + rotation * (glm::vec3{ cos((i + 10.0f) * (3.14f / 180.0f)), sin((i + 10.0f) * (3.14f / 180.0f)), 0.f } * radius), LIGHT_VOLUME_COLOR, 1.f);
		m_context.ShapeDrawer->DrawLine(center + rotation * (glm::vec3{ 0.f, sin(i * (3.14f / 180.0f)), cos(i * (3.14f / 180.0f)) } * radius), center + rotation * (glm::vec3{ 0.f, sin((i + 10.0f) * (3.14f / 180.0f)), cos((i + 10.0f) * (3.14f / 180.0f)) } * radius), LIGHT_VOLUME_COLOR, 1.f);
		m_context.ShapeDrawer->DrawLine(center + rotation * (glm::vec3{ cos(i * (3.14f / 180.0f)), 0.f, sin(i * (3.14f / 180.0f)) } * radius), center + rotation * (glm::vec3{ cos((i + 10.0f) * (3.14f / 180.0f)), 0.f, sin((i + 10.0f) * (3.14f / 180.0f)) } * radius), LIGHT_VOLUME_COLOR, 1.f);
	}

	m_context.Driver->SetCapability(AmberRendering::Settings::ERenderingCapability::DEPTH_TEST, depthTestBackup);
}

glm::mat4 AmberEditor::Core::EditorRenderer::CalculateCameraModelMatrix(AmberCore::ECS::Actor& p_actor)
{
	glm::mat4 translation = glm::translate(glm::mat4(1.0f), p_actor.Transform.GetWorldPosition());
	glm::mat4 rotation = glm::mat4(p_actor.Transform.GetWorldRotation());

	return translation * rotation;
}

void AmberEditor::Core::EditorRenderer::RenderModelAsset(AmberRendering::Resources::Model& p_model)
{
	glm::mat4 model = glm::scale(glm::mat4(1.0f), { 3.f, 3.f, 3.f });
	m_context.Renderer->DrawModelWithSingleMaterial(p_model, m_defaultMaterial, &model);
}

void AmberEditor::Core::EditorRenderer::RenderTextureAsset(AmberRendering::Resources::Texture& p_texture)
{
	glm::mat4 model = glm::rotate(glm::scale(glm::mat4(1.0f), { 5.f, 5.f, 5.f }), 90.f * 0.0174f, glm::vec3(1.0f, 0.0f, 0.0f));

	m_textureMaterial.SetUniform<AmberRendering::Resources::Texture*>("u_DiffuseMap", &p_texture);
	m_context.Renderer->DrawModelWithSingleMaterial(*m_context.EditorResources->GetModel("Plane"), m_textureMaterial, &model);
}

void AmberEditor::Core::EditorRenderer::RenderMaterialAsset(AmberCore::Resources::Material& p_material)
{
	glm::mat4 model = glm::scale(glm::mat4(1.0f), { 3.f, 3.f, 3.f });
	m_context.Renderer->DrawModelWithSingleMaterial(*m_context.EditorResources->GetModel("Sphere"), p_material, &model, &m_emptyMaterial);
}

void AmberEditor::Core::EditorRenderer::RenderModelToStencil(const glm::mat4& p_worldMatrix, AmberRendering::Resources::Model& p_model)
{
	m_context.Renderer->GetDriver().SetStencilMask(0xFF);
	m_context.Renderer->DrawModelWithSingleMaterial(p_model, m_stencilFillMaterial, &p_worldMatrix);
	m_context.Renderer->GetDriver().SetStencilMask(0x00);
}

void AmberEditor::Core::EditorRenderer::RenderModelOutline(const glm::mat4& p_worldMatrix, AmberRendering::Resources::Model& p_model, float p_width)
{
	m_context.Renderer->GetDriver().SetStencilAlgorithm(AmberRendering::Settings::EComparisonAlgorithm::NOTEQUAL, 1, 0xFF);
	m_context.Renderer->GetDriver().SetRasterizationMode(AmberRendering::Settings::ERasterizationMode::LINE);
	m_context.Renderer->GetDriver().SetRasterizationLinesWidth(p_width);
	m_context.Renderer->DrawModelWithSingleMaterial(p_model, m_outlineMaterial, &p_worldMatrix);
	m_context.Renderer->GetDriver().SetRasterizationLinesWidth(1.f);
	m_context.Renderer->GetDriver().SetRasterizationMode(AmberRendering::Settings::ERasterizationMode::FILL);
	m_context.Renderer->GetDriver().SetStencilAlgorithm(AmberRendering::Settings::EComparisonAlgorithm::ALWAYS, 1, 0xFF);
}

void AmberEditor::Core::EditorRenderer::RenderActorOutlinePass(AmberCore::ECS::Actor& p_actor, bool p_toStencil, bool p_isSelected)
{
	float outlineWidth = p_isSelected ? 5.0f : 2.5f;

	m_outlineMaterial.SetUniform("u_Diffuse", p_isSelected ? glm::vec4(1.f, 0.7f, 0.f, 1.0f) : glm::vec4(1.f, 1.f, 0.f, 1.0f));

	if (p_actor.IsActive())
	{
		// Render the static mesh outline and bounding spheres.
		if (auto modelRenderer = p_actor.GetComponent<AmberCore::ECS::Components::CModelRenderer>(); modelRenderer && modelRenderer->GetModel())
		{
			if (p_toStencil)
			{
				RenderModelToStencil(p_actor.Transform.GetWorldMatrix(), *modelRenderer->GetModel());
			}
			else
			{
				RenderModelOutline(p_actor.Transform.GetWorldMatrix(), *modelRenderer->GetModel(), outlineWidth);
			}

			if (p_isSelected && Settings::EditorSettings::SHOW_GEOMETRY_BOUNDS && !p_toStencil)
			{
				RenderBoundingSpheres(*modelRenderer);
			}

			if (p_isSelected && Settings::EditorSettings::SHOW_GEOMETRY_ALIGNED_BOUNDING_BOX && !p_toStencil)
			{
				RenderAlignedBoundingBox(*modelRenderer);
			}
			
			if (p_isSelected && Settings::EditorSettings::SHOW_GEOMETRY_ORIENTED_BOUNDING_BOX && !p_toStencil)
			{
				RenderOrientedBoundingBox(*modelRenderer);
			}
		}

		// Render the camera component outline.
		if (auto cameraComponent = p_actor.GetComponent<AmberCore::ECS::Components::CCamera>(); cameraComponent)
		{
			glm::mat4 model = CalculateCameraModelMatrix(p_actor);

			if (p_toStencil)
			{
				RenderModelToStencil(model, *m_context.EditorResources->GetModel("Camera"));
			}
			else
			{
				RenderModelOutline(model, *m_context.EditorResources->GetModel("Camera"), outlineWidth);
			}

			if (p_isSelected && !p_toStencil)
			{
				RenderCameraFrustum(*cameraComponent);
			}
		}

		if (p_isSelected && !p_toStencil)
		{
			if (p_actor.GetComponent<AmberCore::ECS::Components::CPhysicalObject>())
			{
				RenderActorCollider(p_actor);
			}

			if (auto ambientBoxComp = p_actor.GetComponent<AmberCore::ECS::Components::CAmbientBoxLight>())
			{
				RenderAmbientBoxVolume(*ambientBoxComp);
			}

			if (auto ambientSphereComp = p_actor.GetComponent<AmberCore::ECS::Components::CAmbientSphereLight>())
			{
				RenderAmbientSphereVolume(*ambientSphereComp);
			}

			if (Settings::EditorSettings::SHOW_LIGHT_BOUNDS)
			{
				if (auto light = p_actor.GetComponent<AmberCore::ECS::Components::CLight>())
				{
					RenderLightBounds(*light);
				}
			}
		}

		for (auto& child : p_actor.GetChildren())
		{
			RenderActorOutlinePass(*child, p_toStencil, p_isSelected);
		}
	}
}

void AmberEditor::Core::EditorRenderer::RenderActorOutlinePass(const std::vector<AmberCore::ECS::Actor*>& p_actor, bool p_toStencil, bool p_isSelected)
{
	float outlineWidth = p_isSelected ? 5.0f : 2.5f;

	m_outlineMaterial.SetUniform("u_Diffuse", p_isSelected ? glm::vec4(1.f, 0.7f, 0.f, 1.0f) : glm::vec4(1.f, 1.f, 0.f, 1.0f));

	for (AmberCore::ECS::Actor* actor : p_actor)
	{
		if (actor->IsActive())
		{
			// Render the static mesh outline and bounding spheres.
			if (auto modelRenderer = actor->GetComponent<AmberCore::ECS::Components::CModelRenderer>(); modelRenderer && modelRenderer->GetModel())
			{
				if (p_toStencil)
				{
					RenderModelToStencil(actor->Transform.GetWorldMatrix(), *modelRenderer->GetModel());
				}
				else
				{
					RenderModelOutline(actor->Transform.GetWorldMatrix(), *modelRenderer->GetModel(), outlineWidth);
				}

				if (p_isSelected && Settings::EditorSettings::SHOW_GEOMETRY_BOUNDS && !p_toStencil)
				{
					RenderBoundingSpheres(*modelRenderer);
				}

				if (p_isSelected && Settings::EditorSettings::SHOW_GEOMETRY_ALIGNED_BOUNDING_BOX && !p_toStencil)
				{
					RenderAlignedBoundingBox(*modelRenderer);
				}

				if (p_isSelected && Settings::EditorSettings::SHOW_GEOMETRY_ORIENTED_BOUNDING_BOX && !p_toStencil)
				{
					RenderOrientedBoundingBox(*modelRenderer);
				}
			}

			// Render the camera component outline.
			if (auto cameraComponent = actor->GetComponent<AmberCore::ECS::Components::CCamera>(); cameraComponent)
			{
				glm::mat4 model = CalculateCameraModelMatrix(*actor);

				if (p_toStencil)
				{
					RenderModelToStencil(model, *m_context.EditorResources->GetModel("Camera"));
				}
				else
				{
					RenderModelOutline(model, *m_context.EditorResources->GetModel("Camera"), outlineWidth);
				}

				if (p_isSelected && !p_toStencil)
				{
					RenderCameraFrustum(*cameraComponent);
				}
			}

			if (p_isSelected && !p_toStencil)
			{
				if (actor->GetComponent<AmberCore::ECS::Components::CPhysicalObject>())
				{
					RenderActorCollider(*actor);
				}

				if (auto ambientBoxComp = actor->GetComponent<AmberCore::ECS::Components::CAmbientBoxLight>())
				{
					RenderAmbientBoxVolume(*ambientBoxComp);
				}

				if (auto ambientSphereComp = actor->GetComponent<AmberCore::ECS::Components::CAmbientSphereLight>())
				{
					RenderAmbientSphereVolume(*ambientSphereComp);
				}

				if (Settings::EditorSettings::SHOW_LIGHT_BOUNDS)
				{
					if (auto light = actor->GetComponent<AmberCore::ECS::Components::CLight>())
					{
						RenderLightBounds(*light);
					}
				}
			}

			for (auto& child : actor->GetChildren())
			{
				RenderActorOutlinePass(*child, p_toStencil, p_isSelected);
			}
		}
	}
}

void AmberEditor::Core::EditorRenderer::RenderActorCollider(AmberCore::ECS::Actor& p_actor)
{
	bool depthTestBackup = m_context.Renderer->GetDriver().GetCapability(AmberRendering::Settings::ERenderingCapability::DEPTH_TEST);
	m_context.Renderer->GetDriver().SetCapability(AmberRendering::Settings::ERenderingCapability::DEPTH_TEST, false);

	// Draw the box collider, if any.
	if (auto boxColliderComponent = p_actor.GetComponent<AmberCore::ECS::Components::CPhysicalBox>(); boxColliderComponent)
	{
		glm::quat rotation = p_actor.Transform.GetWorldRotation();
		glm::vec3 center = p_actor.Transform.GetWorldPosition();
		glm::vec3 colliderSize = boxColliderComponent->GetSize();
		glm::vec3 actorScale = p_actor.Transform.GetWorldScale();
		glm::vec3 halfSize = { colliderSize.x * actorScale.x, colliderSize.y * actorScale.y, colliderSize.z * actorScale.z };
		glm::vec3 size = halfSize * 2.f;

		m_context.ShapeDrawer->DrawLine(center + rotation * glm::vec3{ -halfSize.x, -halfSize.y, -halfSize.z }, center + rotation * glm::vec3{ -halfSize.x, -halfSize.y, +halfSize.z }, glm::vec3{ 0.f, 1.f, 0.f }, 1.f);
		m_context.ShapeDrawer->DrawLine(center + rotation * glm::vec3{ -halfSize.x, halfSize.y, -halfSize.z }, center + rotation * glm::vec3{ -halfSize.x, +halfSize.y, +halfSize.z }, glm::vec3{ 0.f, 1.f, 0.f }, 1.f);
		m_context.ShapeDrawer->DrawLine(center + rotation * glm::vec3{ -halfSize.x, -halfSize.y, -halfSize.z }, center + rotation * glm::vec3{ -halfSize.x, +halfSize.y, -halfSize.z }, glm::vec3{ 0.f, 1.f, 0.f }, 1.f);
		m_context.ShapeDrawer->DrawLine(center + rotation * glm::vec3{ -halfSize.x, -halfSize.y, +halfSize.z }, center + rotation * glm::vec3{ -halfSize.x, +halfSize.y, +halfSize.z }, glm::vec3{ 0.f, 1.f, 0.f }, 1.f);
		m_context.ShapeDrawer->DrawLine(center + rotation * glm::vec3{ +halfSize.x, -halfSize.y, -halfSize.z }, center + rotation * glm::vec3{ +halfSize.x, -halfSize.y, +halfSize.z }, glm::vec3{ 0.f, 1.f, 0.f }, 1.f);
		m_context.ShapeDrawer->DrawLine(center + rotation * glm::vec3{ +halfSize.x, halfSize.y, -halfSize.z }, center + rotation * glm::vec3{ +halfSize.x, +halfSize.y, +halfSize.z }, glm::vec3{ 0.f, 1.f, 0.f }, 1.f);
		m_context.ShapeDrawer->DrawLine(center + rotation * glm::vec3{ +halfSize.x, -halfSize.y, -halfSize.z }, center + rotation * glm::vec3{ +halfSize.x, +halfSize.y, -halfSize.z }, glm::vec3{ 0.f, 1.f, 0.f }, 1.f);
		m_context.ShapeDrawer->DrawLine(center + rotation * glm::vec3{ +halfSize.x, -halfSize.y, +halfSize.z }, center + rotation * glm::vec3{ +halfSize.x, +halfSize.y, +halfSize.z }, glm::vec3{ 0.f, 1.f, 0.f }, 1.f);
		m_context.ShapeDrawer->DrawLine(center + rotation * glm::vec3{ -halfSize.x, -halfSize.y, -halfSize.z }, center + rotation * glm::vec3{ +halfSize.x, -halfSize.y, -halfSize.z }, glm::vec3{ 0.f, 1.f, 0.f }, 1.f);
		m_context.ShapeDrawer->DrawLine(center + rotation * glm::vec3{ -halfSize.x, +halfSize.y, -halfSize.z }, center + rotation * glm::vec3{ +halfSize.x, +halfSize.y, -halfSize.z }, glm::vec3{ 0.f, 1.f, 0.f }, 1.f);
		m_context.ShapeDrawer->DrawLine(center + rotation * glm::vec3{ -halfSize.x, -halfSize.y, +halfSize.z }, center + rotation * glm::vec3{ +halfSize.x, -halfSize.y, +halfSize.z }, glm::vec3{ 0.f, 1.f, 0.f }, 1.f);
		m_context.ShapeDrawer->DrawLine(center + rotation * glm::vec3{ -halfSize.x, +halfSize.y, +halfSize.z }, center + rotation * glm::vec3{ +halfSize.x, +halfSize.y, +halfSize.z }, glm::vec3{ 0.f, 1.f, 0.f }, 1.f);
	}

	if (auto sphereColliderComponent = p_actor.GetComponent<AmberCore::ECS::Components::CPhysicalSphere>(); sphereColliderComponent)
	{
		glm::vec3 actorScale = p_actor.Transform.GetWorldScale();
		glm::quat rotation = p_actor.Transform.GetWorldRotation();
		glm::vec3 center = p_actor.Transform.GetWorldPosition();
		float radius = sphereColliderComponent->GetRadius() * std::max(std::max(std::max(actorScale.x, actorScale.y), actorScale.z), 0.0f);

		for (float i = 0; i <= 360.0f; i += 10.0f)
		{
			m_context.ShapeDrawer->DrawLine(center + rotation * (glm::vec3{ cos(i * (3.14f / 180.0f)), sin(i * (3.14f / 180.0f)), 0.f } * radius), center + rotation * (glm::vec3{ cos((i + 10.0f) * (3.14f / 180.0f)), sin((i + 10.0f) * (3.14f / 180.0f)), 0.f } * radius), glm::vec3{ 0.f, 1.f, 0.f }, 1.f);
			m_context.ShapeDrawer->DrawLine(center + rotation * (glm::vec3{ 0.f, sin(i * (3.14f / 180.0f)), cos(i * (3.14f / 180.0f)) } * radius), center + rotation * (glm::vec3{ 0.f, sin((i + 10.0f) * (3.14f / 180.0f)), cos((i + 10.0f) * (3.14f / 180.0f)) } * radius), glm::vec3{ 0.f, 1.f, 0.f }, 1.f);
			m_context.ShapeDrawer->DrawLine(center + rotation * (glm::vec3{ cos(i * (3.14f / 180.0f)), 0.f, sin(i * (3.14f / 180.0f)) } * radius), center + rotation * (glm::vec3{ cos((i + 10.0f) * (3.14f / 180.0f)), 0.f, sin((i + 10.0f) * (3.14f / 180.0f)) } * radius), glm::vec3{ 0.f, 1.f, 0.f }, 1.f);
		}
	}

	// Draw the capsule collider, if any.
	if (auto capsuleColliderComponent = p_actor.GetComponent<AmberCore::ECS::Components::CPhysicalCapsule>(); capsuleColliderComponent)
	{
		float radius = abs(capsuleColliderComponent->GetRadius() * std::max(std::max(p_actor.Transform.GetWorldScale().x, p_actor.Transform.GetWorldScale().z), 0.f));
		float height = abs(capsuleColliderComponent->GetHeight() * p_actor.Transform.GetWorldScale().y);
		float halfHeight = height / 2;

		glm::vec3 actorScale = p_actor.Transform.GetWorldScale();
		glm::quat rotation = p_actor.Transform.GetWorldRotation();
		glm::vec3 center = p_actor.Transform.GetWorldPosition();

		glm::vec3 hVec = { 0.0f, halfHeight, 0.0f };
		for (float i = 0; i < 360.0f; i += 10.0f)
		{
			m_context.ShapeDrawer->DrawLine(center + rotation * (hVec + glm::vec3{ cos(i * (3.14f / 180.0f)), 0.f, sin(i * (3.14f / 180.0f)) } * radius), center + rotation * (hVec + glm::vec3{ cos((i + 10.0f) * (3.14f / 180.0f)), 0.f, sin((i + 10.0f) * (3.14f / 180.0f)) } * radius), glm::vec3{ 0.f, 1.f, 0.f }, 1.f);
			m_context.ShapeDrawer->DrawLine(center + rotation * (-hVec + glm::vec3{ cos(i * (3.14f / 180.0f)), 0.f, sin(i * (3.14f / 180.0f)) } * radius), center + rotation * (-hVec + glm::vec3{ cos((i + 10.0f) * (3.14f / 180.0f)), 0.f, sin((i + 10.0f) * (3.14f / 180.0f)) } * radius), glm::vec3{ 0.f, 1.f, 0.f }, 1.f);

			if (i < 180.f)
			{
				m_context.ShapeDrawer->DrawLine(center + rotation * (hVec + glm::vec3{ cos(i * (3.14f / 180.0f)), sin(i * (3.14f / 180.0f)), 0.f } * radius), center + rotation * (hVec + glm::vec3{ cos((i + 10.0f) * (3.14f / 180.0f)), sin((i + 10.0f) * (3.14f / 180.0f)), 0.f } * radius), glm::vec3{ 0.f, 1.f, 0.f }, 1.f);
				m_context.ShapeDrawer->DrawLine(center + rotation * (hVec + glm::vec3{ 0.f, sin(i * (3.14f / 180.0f)), cos(i * (3.14f / 180.0f)) } * radius), center + rotation * (hVec + glm::vec3{ 0.f, sin((i + 10.0f) * (3.14f / 180.0f)), cos((i + 10.0f) * (3.14f / 180.0f)) } * radius), glm::vec3{ 0.f, 1.f, 0.f }, 1.f);
			}
			else
			{
				m_context.ShapeDrawer->DrawLine(center + rotation * (-hVec + glm::vec3{ cos(i * (3.14f / 180.0f)), sin(i * (3.14f / 180.0f)), 0.f } * radius), center + rotation * (-hVec + glm::vec3{ cos((i + 10.0f) * (3.14f / 180.0f)), sin((i + 10.0f) * (3.14f / 180.0f)), 0.f } * radius), glm::vec3{ 0.f, 1.f, 0.f }, 1.f);
				m_context.ShapeDrawer->DrawLine(center + rotation * (-hVec + glm::vec3{ 0.f, sin(i * (3.14f / 180.0f)), cos(i * (3.14f / 180.0f)) } * radius), center + rotation * (-hVec + glm::vec3{ 0.f, sin((i + 10.0f) * (3.14f / 180.0f)), cos((i + 10.0f) * (3.14f / 180.0f)) } * radius), glm::vec3{ 0.f, 1.f, 0.f }, 1.f);
			}
		}

		m_context.ShapeDrawer->DrawLine(center + rotation * (glm::vec3{ -radius, -halfHeight, 0.f }), center + rotation * (glm::vec3{ -radius, +halfHeight, 0.f }), glm::vec3{ 0.f, 1.f, 0.f }, 1.f);
		m_context.ShapeDrawer->DrawLine(center + rotation * (glm::vec3{ radius, -halfHeight, 0.f }), center + rotation * (glm::vec3{ radius, +halfHeight, 0.f }), glm::vec3{ 0.f, 1.f, 0.f }, 1.f);
		m_context.ShapeDrawer->DrawLine(center + rotation * (glm::vec3{ 0.f, -halfHeight, -radius }), center + rotation * (glm::vec3{ 0.f, +halfHeight, -radius }), glm::vec3{ 0.f, 1.f, 0.f }, 1.f);
		m_context.ShapeDrawer->DrawLine(center + rotation * (glm::vec3{ 0.f, -halfHeight, radius }), center + rotation * (glm::vec3{ 0.f, +halfHeight, radius }), glm::vec3{ 0.f, 1.f, 0.f }, 1.f);
	}

	m_context.Renderer->GetDriver().SetCapability(AmberRendering::Settings::ERenderingCapability::DEPTH_TEST, depthTestBackup);
	m_context.Renderer->GetDriver().SetRasterizationLinesWidth(1.0f);
}

void AmberEditor::Core::EditorRenderer::RenderBoundingSpheres(AmberCore::ECS::Components::CModelRenderer& p_modelRenderer)
{
	bool depthTestBackup = m_context.Renderer->GetDriver().GetCapability(AmberRendering::Settings::ERenderingCapability::DEPTH_TEST);
	m_context.Renderer->GetDriver().SetCapability(AmberRendering::Settings::ERenderingCapability::DEPTH_TEST, false);

	if (AmberRendering::Resources::Model* model = p_modelRenderer.GetModel())
	{
		AmberCore::ECS::Actor& actor = p_modelRenderer.Owner;

		glm::vec3 actorScale = actor.Transform.GetWorldScale();
		glm::quat actorRotation = actor.Transform.GetWorldRotation();
		glm::vec3 actorPosition = actor.Transform.GetWorldPosition();

		const AmberRendering::Geometry::BoundingSphere& modelBoundingSphere = model->GetBoundingSphere();

		float radiusScale = std::max(std::max(std::max(actorScale.x, actorScale.y), actorScale.z), 0.0f);
		float scaledRadius = modelBoundingSphere.Radius * radiusScale;
		glm::vec3 sphereOffset = actorRotation * modelBoundingSphere.Position * radiusScale;

		glm::vec3 boundingSphereCenter = actorPosition + sphereOffset;

		for (float i = 0; i <= 360.0f; i += 10.0f)
		{
			m_context.ShapeDrawer->DrawLine(boundingSphereCenter + actorRotation * (glm::vec3{ cos(i * (3.14f / 180.0f)), sin(i * (3.14f / 180.0f)), 0.f } * scaledRadius), boundingSphereCenter + actorRotation * (glm::vec3{ cos((i + 10.0f) * (3.14f / 180.0f)), sin((i + 10.0f) * (3.14f / 180.0f)), 0.f } * scaledRadius), DEBUG_BOUNDS_COLOR, 1.f);
			m_context.ShapeDrawer->DrawLine(boundingSphereCenter + actorRotation * (glm::vec3{ 0.f, sin(i * (3.14f / 180.0f)), cos(i * (3.14f / 180.0f)) } * scaledRadius), boundingSphereCenter + actorRotation * (glm::vec3{ 0.f, sin((i + 10.0f) * (3.14f / 180.0f)), cos((i + 10.0f) * (3.14f / 180.0f)) } * scaledRadius), DEBUG_BOUNDS_COLOR, 1.f);
			m_context.ShapeDrawer->DrawLine(boundingSphereCenter + actorRotation * (glm::vec3{ cos(i * (3.14f / 180.0f)), 0.f, sin(i * (3.14f / 180.0f)) } * scaledRadius), boundingSphereCenter + actorRotation * (glm::vec3{ cos((i + 10.0f) * (3.14f / 180.0f)), 0.f, sin((i + 10.0f) * (3.14f / 180.0f)) } * scaledRadius), DEBUG_BOUNDS_COLOR, 1.f);
		}
	}

	m_context.Renderer->GetDriver().SetCapability(AmberRendering::Settings::ERenderingCapability::DEPTH_TEST, depthTestBackup);
}

void AmberEditor::Core::EditorRenderer::RenderAlignedBoundingBox(AmberCore::ECS::Components::CModelRenderer& p_modelRenderer)
{
	bool depthTestBackup = m_context.Renderer->GetDriver().GetCapability(AmberRendering::Settings::ERenderingCapability::DEPTH_TEST);
	m_context.Renderer->GetDriver().SetCapability(AmberRendering::Settings::ERenderingCapability::DEPTH_TEST, false);

	if (AmberRendering::Resources::Model* model = p_modelRenderer.GetModel())
	{
		AmberCore::ECS::Actor& actor = p_modelRenderer.Owner;

		const AmberRendering::Geometry::BoundingBox& modelBoundingBox = model->GetBoundingBox();

		const glm::vec3 topFrontRight = modelBoundingBox.Max;
		const glm::vec3 bottomBackLeft = modelBoundingBox.Min;

		const glm::vec3 topFrontLeft{ modelBoundingBox.Min.x, modelBoundingBox.Max.y, modelBoundingBox.Max.z };
		const glm::vec3 topBackLeft{ modelBoundingBox.Min.x, modelBoundingBox.Max.y, modelBoundingBox.Min.z };
		const glm::vec3 topBackRight{ modelBoundingBox.Max.x, modelBoundingBox.Max.y, modelBoundingBox.Min.z };
		const glm::vec3 bottomFrontRight{ modelBoundingBox.Max.x, modelBoundingBox.Min.y, modelBoundingBox.Max.z };
		const glm::vec3 bottomFrontLeft{ modelBoundingBox.Min.x, modelBoundingBox.Min.y, modelBoundingBox.Max.z };
		const glm::vec3 bottomBackRight{ modelBoundingBox.Max.x, modelBoundingBox.Min.y, modelBoundingBox.Min.z };

		const glm::vec3 corners[8]{ topFrontRight, topFrontLeft, topBackRight, topBackLeft, bottomFrontRight, bottomFrontLeft, bottomBackRight, bottomBackLeft };

		glm::vec3 worldSpaceMin = glm::vec3(std::numeric_limits<float>::max());
		glm::vec3 worldSpaceMax = glm::vec3(std::numeric_limits<float>::lowest());

		const glm::mat4& worldMatrix = actor.Transform.GetWorldMatrix();

		for (const glm::vec3& corner : corners)
		{
			glm::vec3 worldSpaceCorner = worldMatrix * glm::vec4(corner, 1.0f);

			worldSpaceMin.x = std::min(worldSpaceMin.x, worldSpaceCorner.x);
			worldSpaceMin.y = std::min(worldSpaceMin.y, worldSpaceCorner.y);
			worldSpaceMin.z = std::min(worldSpaceMin.z, worldSpaceCorner.z);

			worldSpaceMax.x = std::max(worldSpaceMax.x, worldSpaceCorner.x);
			worldSpaceMax.y = std::max(worldSpaceMax.y, worldSpaceCorner.y);
			worldSpaceMax.z = std::max(worldSpaceMax.z, worldSpaceCorner.z);
		}

		glm::vec3 halfSize = (worldSpaceMax - worldSpaceMin) / 2.0f;
		glm::vec3 center = (worldSpaceMin + worldSpaceMax) / 2.0f;

		m_context.ShapeDrawer->DrawLine(center + glm::vec3{ -halfSize.x, -halfSize.y, -halfSize.z }, center + glm::vec3{ -halfSize.x, -halfSize.y, +halfSize.z }, glm::vec3{ 0.f, 1.f, 0.f }, 1.f);
		m_context.ShapeDrawer->DrawLine(center + glm::vec3{ -halfSize.x, halfSize.y, -halfSize.z }, center + glm::vec3{ -halfSize.x, +halfSize.y, +halfSize.z }, glm::vec3{ 0.f, 1.f, 0.f }, 1.f);
		m_context.ShapeDrawer->DrawLine(center + glm::vec3{ -halfSize.x, -halfSize.y, -halfSize.z }, center + glm::vec3{ -halfSize.x, +halfSize.y, -halfSize.z }, glm::vec3{ 0.f, 1.f, 0.f }, 1.f);
		m_context.ShapeDrawer->DrawLine(center + glm::vec3{ -halfSize.x, -halfSize.y, +halfSize.z }, center + glm::vec3{ -halfSize.x, +halfSize.y, +halfSize.z }, glm::vec3{ 0.f, 1.f, 0.f }, 1.f);
		m_context.ShapeDrawer->DrawLine(center + glm::vec3{ +halfSize.x, -halfSize.y, -halfSize.z }, center + glm::vec3{ +halfSize.x, -halfSize.y, +halfSize.z }, glm::vec3{ 0.f, 1.f, 0.f }, 1.f);
		m_context.ShapeDrawer->DrawLine(center + glm::vec3{ +halfSize.x, halfSize.y, -halfSize.z }, center + glm::vec3{ +halfSize.x, +halfSize.y, +halfSize.z }, glm::vec3{ 0.f, 1.f, 0.f }, 1.f);
		m_context.ShapeDrawer->DrawLine(center + glm::vec3{ +halfSize.x, -halfSize.y, -halfSize.z }, center + glm::vec3{ +halfSize.x, +halfSize.y, -halfSize.z }, glm::vec3{ 0.f, 1.f, 0.f }, 1.f);
		m_context.ShapeDrawer->DrawLine(center + glm::vec3{ +halfSize.x, -halfSize.y, +halfSize.z }, center + glm::vec3{ +halfSize.x, +halfSize.y, +halfSize.z }, glm::vec3{ 0.f, 1.f, 0.f }, 1.f);
		m_context.ShapeDrawer->DrawLine(center + glm::vec3{ -halfSize.x, -halfSize.y, -halfSize.z }, center + glm::vec3{ +halfSize.x, -halfSize.y, -halfSize.z }, glm::vec3{ 0.f, 1.f, 0.f }, 1.f);
		m_context.ShapeDrawer->DrawLine(center + glm::vec3{ -halfSize.x, +halfSize.y, -halfSize.z }, center + glm::vec3{ +halfSize.x, +halfSize.y, -halfSize.z }, glm::vec3{ 0.f, 1.f, 0.f }, 1.f);
		m_context.ShapeDrawer->DrawLine(center + glm::vec3{ -halfSize.x, -halfSize.y, +halfSize.z }, center + glm::vec3{ +halfSize.x, -halfSize.y, +halfSize.z }, glm::vec3{ 0.f, 1.f, 0.f }, 1.f);
		m_context.ShapeDrawer->DrawLine(center + glm::vec3{ -halfSize.x, +halfSize.y, +halfSize.z }, center + glm::vec3{ +halfSize.x, +halfSize.y, +halfSize.z }, glm::vec3{ 0.f, 1.f, 0.f }, 1.f);
	}

	m_context.Renderer->GetDriver().SetCapability(AmberRendering::Settings::ERenderingCapability::DEPTH_TEST, depthTestBackup);
}

void AmberEditor::Core::EditorRenderer::RenderOrientedBoundingBox(AmberCore::ECS::Components::CModelRenderer& p_modelRenderer)
{
	bool depthTestBackup = m_context.Renderer->GetDriver().GetCapability(AmberRendering::Settings::ERenderingCapability::DEPTH_TEST);
	m_context.Renderer->GetDriver().SetCapability(AmberRendering::Settings::ERenderingCapability::DEPTH_TEST, false);

	if (AmberRendering::Resources::Model* model = p_modelRenderer.GetModel())
	{
		AmberCore::ECS::Actor& actor = p_modelRenderer.Owner;

		const AmberRendering::Geometry::BoundingBox& modelBoundingBox = model->GetBoundingBox();

		const glm::vec3 topFrontRight = modelBoundingBox.Max;
		const glm::vec3 bottomBackLeft = modelBoundingBox.Min;

		const glm::vec3 topFrontLeft{ modelBoundingBox.Min.x, modelBoundingBox.Max.y, modelBoundingBox.Max.z };
		const glm::vec3 topBackLeft{ modelBoundingBox.Min.x, modelBoundingBox.Max.y, modelBoundingBox.Min.z };
		const glm::vec3 topBackRight{ modelBoundingBox.Max.x, modelBoundingBox.Max.y, modelBoundingBox.Min.z };
		const glm::vec3 bottomFrontRight{ modelBoundingBox.Max.x, modelBoundingBox.Min.y, modelBoundingBox.Max.z };
		const glm::vec3 bottomFrontLeft{ modelBoundingBox.Min.x, modelBoundingBox.Min.y, modelBoundingBox.Max.z };
		const glm::vec3 bottomBackRight{ modelBoundingBox.Max.x, modelBoundingBox.Min.y, modelBoundingBox.Min.z };

		glm::vec3 corners[8]{ topFrontRight, topFrontLeft, topBackRight, topBackLeft, bottomFrontRight, bottomFrontLeft, bottomBackRight, bottomBackLeft };

		const glm::mat4& worldMatrix = actor.Transform.GetWorldMatrix();

		for (int i = 0; i < 8; i++)
		{
			corners[i] = worldMatrix * glm::vec4(corners[i], 1.0f);
		}

		m_context.ShapeDrawer->DrawLine(corners[7], corners[5], glm::vec3{ 0.f, 1.f, 0.f }, 1.f);
		m_context.ShapeDrawer->DrawLine(corners[3], corners[1], glm::vec3{ 0.f, 1.f, 0.f }, 1.f);
		m_context.ShapeDrawer->DrawLine(corners[7], corners[3], glm::vec3{ 0.f, 1.f, 0.f }, 1.f);
		m_context.ShapeDrawer->DrawLine(corners[5], corners[1], glm::vec3{ 0.f, 1.f, 0.f }, 1.f);
		m_context.ShapeDrawer->DrawLine(corners[6], corners[4], glm::vec3{ 0.f, 1.f, 0.f }, 1.f);
		m_context.ShapeDrawer->DrawLine(corners[2], corners[0], glm::vec3{ 0.f, 1.f, 0.f }, 1.f);
		m_context.ShapeDrawer->DrawLine(corners[6], corners[2], glm::vec3{ 0.f, 1.f, 0.f }, 1.f);
		m_context.ShapeDrawer->DrawLine(corners[4], corners[0], glm::vec3{ 0.f, 1.f, 0.f }, 1.f);
		m_context.ShapeDrawer->DrawLine(corners[7], corners[6], glm::vec3{ 0.f, 1.f, 0.f }, 1.f);
		m_context.ShapeDrawer->DrawLine(corners[3], corners[2], glm::vec3{ 0.f, 1.f, 0.f }, 1.f);
		m_context.ShapeDrawer->DrawLine(corners[5], corners[4], glm::vec3{ 0.f, 1.f, 0.f }, 1.f);
		m_context.ShapeDrawer->DrawLine(corners[1], corners[0], glm::vec3{ 0.f, 1.f, 0.f }, 1.f);
	}

	m_context.Renderer->GetDriver().SetCapability(AmberRendering::Settings::ERenderingCapability::DEPTH_TEST, depthTestBackup);
}

void AmberEditor::Core::EditorRenderer::RenderLightBounds(AmberCore::ECS::Components::CLight& p_light)
{
	bool depthTestBackup = m_context.Renderer->GetDriver().GetCapability(AmberRendering::Settings::ERenderingCapability::DEPTH_TEST);
	m_context.Renderer->GetDriver().SetCapability(AmberRendering::Settings::ERenderingCapability::DEPTH_TEST, false);

	AmberRendering::Entities::Light& data = p_light.GetData();

	glm::quat rotation = data.GetTransform().GetWorldRotation();
	glm::vec3 center = data.GetTransform().GetWorldPosition();
	float radius = data.GetEffectRange();

	if (!std::isinf(radius))
	{
		for (float i = 0; i <= 360.0f; i += 10.0f)
		{
			m_context.ShapeDrawer->DrawLine(center + rotation * (glm::vec3{ cos(i * (3.14f / 180.0f)), sin(i * (3.14f / 180.0f)), 0.f } * radius), center + rotation * (glm::vec3{ cos((i + 10.0f) * (3.14f / 180.0f)), sin((i + 10.0f) * (3.14f / 180.0f)), 0.f } * radius), DEBUG_BOUNDS_COLOR, 1.f);
			m_context.ShapeDrawer->DrawLine(center + rotation * (glm::vec3{ 0.f, sin(i * (3.14f / 180.0f)), cos(i * (3.14f / 180.0f)) } * radius), center + rotation * (glm::vec3{ 0.f, sin((i + 10.0f) * (3.14f / 180.0f)), cos((i + 10.0f) * (3.14f / 180.0f)) } * radius), DEBUG_BOUNDS_COLOR, 1.f);
			m_context.ShapeDrawer->DrawLine(center + rotation * (glm::vec3{ cos(i * (3.14f / 180.0f)), 0.f, sin(i * (3.14f / 180.0f)) } * radius), center + rotation * (glm::vec3{ cos((i + 10.0f) * (3.14f / 180.0f)), 0.f, sin((i + 10.0f) * (3.14f / 180.0f)) } * radius), DEBUG_BOUNDS_COLOR, 1.f);
		}
	}

	m_context.Renderer->GetDriver().SetCapability(AmberRendering::Settings::ERenderingCapability::DEPTH_TEST, depthTestBackup);
}

void AmberEditor::Core::EditorRenderer::RenderGizmo(const glm::vec3& p_position, const glm::quat& p_rotation, Core::EGizmoOperation p_operation, bool p_pickable, int p_highlightedAxis)
{
	glm::mat4 model = glm::translate(glm::mat4(1.0f), p_position) * glm::mat4_cast(glm::normalize(p_rotation));

	AmberRendering::Resources::Model* arrowModel = nullptr;

	if (!p_pickable)
	{
		glm::mat4 sphereModel = model * glm::scale(glm::mat4(1.0f), { 0.1f, 0.1f, 0.1f });
		m_context.Renderer->DrawModelWithSingleMaterial(*m_context.EditorResources->GetModel("Sphere"), m_gizmoBallMaterial, &sphereModel);
		m_gizmoArrowMaterial.SetUniform("u_HighlightedAxis", p_highlightedAxis);

		switch (p_operation)
		{
		case EGizmoOperation::TRANSLATE:
			arrowModel = m_context.EditorResources->GetModel("Arrow_Translate");
			break;
		case EGizmoOperation::ROTATE:
			arrowModel = m_context.EditorResources->GetModel("Arrow_Rotate");
			break;
		case EGizmoOperation::SCALE:
			arrowModel = m_context.EditorResources->GetModel("Arrow_Scale");
			break;
		}
	}
	else
	{
		arrowModel = m_context.EditorResources->GetModel("Arrow_Picking");
	}

	if (arrowModel)
	{
		m_context.Renderer->DrawModelWithSingleMaterial(*arrowModel, p_pickable ? m_gizmoPickingMaterial : m_gizmoArrowMaterial, &model);
	}
}

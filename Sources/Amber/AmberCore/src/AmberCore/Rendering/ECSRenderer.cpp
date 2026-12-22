#include "Amberpch.h"

#include "AmberCore/Rendering/ECSRenderer.h"

#include "AmberCore/ECS/Actor.h"
#include "AmberCore/ECS/Components/CAmbientBoxLight.h"
#include "AmberCore/ECS/Components/CLight.h"
#include "AmberCore/ECS/Components/CMaterialRenderer.h"
#include "AmberCore/ECS/Components/CModelRenderer.h"
#include "AmberCore/SceneSystem/Scene.h"
#include "AmberDebug/Assertion.h"
#include "AmberRendering/Resources/ETextureFilteringMode.h"
#include "AmberRendering/Resources/Loaders/TextureLoader.h"
#include "AmberRendering/Resources/Model.h"
#include "AmberTools/Analytics/Profiling/ProfilerSpy.h"

AmberCore::Rendering::ECSRenderer::ECSRenderer(AmberRendering::Context::Driver& p_driver) :
Renderer(p_driver),
m_emptyTexture(AmberRendering::Resources::Loaders::TextureLoader::CreateColor
(
	(255 << 24) | (255 << 16) | (255 << 8) | 255,
	AmberRendering::Resources::ETextureFilteringMode::NEAREST,
	AmberRendering::Resources::ETextureFilteringMode::NEAREST,
	false
))
{
}

AmberCore::Rendering::ECSRenderer::~ECSRenderer()
{
	AmberRendering::Resources::Loaders::TextureLoader::Destroy(m_emptyTexture);
}

std::pair<AmberCore::Rendering::ECSRenderer::OpaqueDrawables, AmberCore::Rendering::ECSRenderer::TransparentDrawables>
AmberCore::Rendering::ECSRenderer::FindAndSortDrawables(const SceneSystem::Scene& p_scene, const glm::vec3& p_cameraPosition, AmberCore::Resources::Material* p_defaultMaterial)
{
	OpaqueDrawables opaqueDrawables;
	TransparentDrawables transparentDrawables;

	for (const ECS::Components::CModelRenderer* modelRenderer : p_scene.GetFastAccessComponents().ModelRenderers)
	{
		if (modelRenderer->Owner.IsActive())
		{
			if (AmberRendering::Resources::Model* const model = modelRenderer->GetModel())
			{
				float distanceToActor = glm::distance(modelRenderer->Owner.Transform.GetWorldPosition(), p_cameraPosition);

				if (ECS::Components::CMaterialRenderer* const materialRenderer = modelRenderer->Owner.GetComponent<ECS::Components::CMaterialRenderer>())
				{
					const AmberMaths::Transform& transform = modelRenderer->Owner.Transform.GetTransform();

					const ECS::Components::CMaterialRenderer::MaterialList& materials = materialRenderer->GetMaterials();

					for (AmberRendering::Resources::Mesh* mesh : model->GetMeshes())
					{
						AmberCore::Resources::Material* material = nullptr;

						if (mesh->GetMaterialIndex() < MAX_MATERIAL_COUNT)
						{
							material = materials.at(mesh->GetMaterialIndex());
							if (!material || !material->GetShader())
							{
								material = p_defaultMaterial;
							}
						}

						if (material)
						{
							Drawable element = { transform.GetWorldMatrix(), mesh, material, materialRenderer->GetUserMatrix() };

							if (material->IsBlendable())
							{
								transparentDrawables.emplace(distanceToActor, element);
							}
							else
							{
								opaqueDrawables.emplace(distanceToActor, element);
							}
						}
					}
				}
			}
		}
	}

	return { opaqueDrawables, transparentDrawables };
}

std::pair<AmberCore::Rendering::ECSRenderer::OpaqueDrawables, AmberCore::Rendering::ECSRenderer::TransparentDrawables>
AmberCore::Rendering::ECSRenderer::FindAndSortFrustumCulledDrawables(const SceneSystem::Scene& p_scene, const glm::vec3& p_cameraPosition, const AmberRendering::Data::Frustum& p_frustum, AmberCore::Resources::Material* p_defaultMaterial)
{
	OpaqueDrawables opaqueDrawables;
	TransparentDrawables transparentDrawables;

	for (ECS::Components::CModelRenderer* modelRenderer : p_scene.GetFastAccessComponents().ModelRenderers)
	{
		ECS::Actor& owner = modelRenderer->Owner;

		if (owner.IsActive())
		{
			if (AmberRendering::Resources::Model* const model = modelRenderer->GetModel())
			{
				if (ECS::Components::CMaterialRenderer* const materialRenderer = owner.GetComponent<ECS::Components::CMaterialRenderer>())
				{
					AmberMaths::Transform& transform = owner.Transform.GetTransform();

					AmberRendering::Settings::ECullingOptions cullingOptions = AmberRendering::Settings::ECullingOptions::NONE;

					if (modelRenderer->GetFrustumBehavior() != AmberRendering::Settings::EFrustumBehavior::DISABLED)
					{
						cullingOptions |= AmberRendering::Settings::ECullingOptions::FRUSTUM_PER_MODEL;
					}

					if (modelRenderer->GetFrustumBehavior() == AmberRendering::Settings::EFrustumBehavior::CULL_MESHES)
					{
						cullingOptions |= AmberRendering::Settings::ECullingOptions::FRUSTUM_PER_MESH;
					}

					std::vector<AmberRendering::Resources::Mesh*> meshes;

					{
						PROFILER_SPY("Frustum Culling");
						meshes = GetMeshesInFrustum(*model, modelRenderer->GetFrustumBehavior(), modelRenderer->GetFrustumBounding(), modelRenderer->GetCustomBoundingSphere(), transform, p_frustum, cullingOptions);
					}

					if (!meshes.empty())
					{
						float distanceToActor = glm::distance(transform.GetWorldPosition(), p_cameraPosition);
						const ECS::Components::CMaterialRenderer::MaterialList& materials = materialRenderer->GetMaterials();

						for (AmberRendering::Resources::Mesh* mesh : meshes)
						{
							AmberCore::Resources::Material* material = nullptr;

							if (mesh->GetMaterialIndex() < MAX_MATERIAL_COUNT)
							{
								material = materials.at(mesh->GetMaterialIndex());
								if (!material || !material->GetShader())
								{
									material = p_defaultMaterial;
								}
							}

							if (material)
							{
								Drawable element = { transform.GetWorldMatrix(), mesh, material, materialRenderer->GetUserMatrix() };

								if (material->IsBlendable())
								{
									transparentDrawables.emplace(distanceToActor, element);
								}
								else
								{
									opaqueDrawables.emplace(distanceToActor, element);
								}
							}
						}
					}
				}
			}
		}
	}

	return { opaqueDrawables, transparentDrawables };
}

void AmberCore::Rendering::ECSRenderer::DrawDrawable(const Drawable& p_toDraw)
{
	AE_ASSERT(m_userMatrixSender != nullptr, "The user matrix sender must be registered before drawing");

	m_userMatrixSender(std::get<3>(p_toDraw));
	DrawMesh(*std::get<1>(p_toDraw), *std::get<2>(p_toDraw), &std::get<0>(p_toDraw));
}

void AmberCore::Rendering::ECSRenderer::DrawModelWithSingleMaterial(AmberRendering::Resources::Model& p_model, AmberCore::Resources::Material& p_material, glm::mat4 const* p_modelMatrix, AmberCore::Resources::Material* p_defaultMaterial)
{
	if (p_modelMatrix)
	{
		AE_ASSERT(m_modelMatrixSender != nullptr, "The model matrix sender must be registered before drawing");

		m_modelMatrixSender(*p_modelMatrix);
	}

	for (AmberRendering::Resources::Mesh* mesh : p_model.GetMeshes())
	{
		if (AmberCore::Resources::Material* material = p_material.GetShader() ? &p_material : p_defaultMaterial)
		{
			DrawMesh(*mesh, *material, nullptr);
		}
	}
}

void AmberCore::Rendering::ECSRenderer::RegisterModelMatrixSender(std::function<void(glm::mat4)> p_modelMatrixSender)
{
	m_modelMatrixSender = std::move(p_modelMatrixSender);
}

void AmberCore::Rendering::ECSRenderer::RegisterUserMatrixSender(std::function<void(glm::mat4)> p_userMatrixSender)
{
	m_userMatrixSender = p_userMatrixSender;
}

void AmberCore::Rendering::ECSRenderer::DrawMesh(AmberRendering::Resources::Mesh& p_mesh, const AmberCore::Resources::Material& p_material, glm::mat4 const* p_modelMatrix)
{
	if (p_material.HasShader() && p_material.GetGPUInstances() > 0)
	{
		if (p_modelMatrix)
		{
			AE_ASSERT(m_modelMatrixSender != nullptr, "The model matrix sender must be registered before drawing");

			m_modelMatrixSender(*p_modelMatrix);
		}

		const uint8_t stateMask = p_material.GenerateStateMask();
		ApplyStateMask(stateMask);

		p_material.Bind(m_emptyTexture);
		Draw(p_mesh, AmberRendering::Settings::EPrimitiveMode::TRIANGLES, p_material.GetGPUInstances());
		p_material.Unbind();
	}
}

std::vector<glm::mat4> AmberCore::Rendering::ECSRenderer::FindLightMatrices(const SceneSystem::Scene& p_scene)
{
	std::vector<glm::mat4> result;

	const SceneSystem::Scene::FastAccessComponents& fastAccessComponents = p_scene.GetFastAccessComponents();

	for (ECS::Components::CLight* const light : fastAccessComponents.Lights)
	{
		if (light->Owner.IsActive())
		{
			if (dynamic_cast<ECS::Components::CAmbientBoxLight*>(light))
			{
				result.push_back(light->GetData().GenerateMatrix(true));
			}
			else
			{
				result.push_back(light->GetData().GenerateMatrix());
			}
		}
	}

	return result;
}

std::vector<glm::mat4> AmberCore::Rendering::ECSRenderer::FindLightMatricesInFrustum(const SceneSystem::Scene& p_scene, const AmberRendering::Data::Frustum& p_frustum)
{
	std::vector<glm::mat4> result;

	const SceneSystem::Scene::FastAccessComponents& fastAccessComponents = p_scene.GetFastAccessComponents();

	for (ECS::Components::CLight* const light : fastAccessComponents.Lights)
	{
		if (light->Owner.IsActive())
		{
			const AmberRendering::Entities::Light& lightData = light->GetData();
			const glm::vec3& position = lightData.GetTransform().GetWorldPosition();
			float effectRange = lightData.GetEffectRange();

			if (std::isinf(effectRange) || p_frustum.SphereInFrustum(position.x, position.y, position.z, effectRange))
			{
				if (dynamic_cast<ECS::Components::CAmbientBoxLight*>(light))
				{
					result.push_back(lightData.GenerateMatrix(true));
				}
				else
				{
					result.push_back(lightData.GenerateMatrix());
				}
			}
		}
	}

	return result;
}

void AmberCore::Rendering::ECSRenderer::RenderScene(const SceneSystem::Scene& p_scene, const glm::vec3& p_cameraPosition, const AmberRendering::Entities::Camera& p_camera, const AmberRendering::Data::Frustum* p_customFrustum, AmberCore::Resources::Material* p_defaultMaterial)
{
	OpaqueDrawables opaqueMeshes;
	TransparentDrawables transparentMeshes;

	if (p_camera.HasFrustumGeometryCulling())
	{
		const AmberRendering::Data::Frustum& frustum = p_customFrustum ? *p_customFrustum : p_camera.GetFrustum();
		std::tie(opaqueMeshes, transparentMeshes) = FindAndSortFrustumCulledDrawables(p_scene, p_cameraPosition, frustum, p_defaultMaterial);
	}
	else
	{
		std::tie(opaqueMeshes, transparentMeshes) = FindAndSortDrawables(p_scene, p_cameraPosition, p_defaultMaterial);
	}

	for (const auto& [distance, drawable] : opaqueMeshes)
	{
		DrawDrawable(drawable);
	}

	for (const auto& [distance, drawable] : transparentMeshes)
	{
		DrawDrawable(drawable);
	}
}

AmberCore::ECS::Components::CCamera* AmberCore::Rendering::ECSRenderer::FindMainCamera(const SceneSystem::Scene& p_scene)
{
	for (ECS::Components::CCamera* camera : p_scene.GetFastAccessComponents().Cameras)
	{
		if (camera->Owner.IsActive())
		{
			return camera;
		}
	}

	return nullptr;
}

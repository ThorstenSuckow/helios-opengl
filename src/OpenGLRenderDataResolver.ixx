/**
 * @file OpenGLRenderDataResolver.ixx
 * @brief Concrete resolver for consuming helios ecs handles as  low-level data for OpenGL draw calls.
 */
module;

#include <glad/gl.h>
#include <utility>
#include <optional>
#include <cassert>
#include <typeinfo>
#include <helios-opengl-config.h>

export module helios.opengl.OpenGLRenderDataResolver;

import helios.ecs;

import helios.engine.scene.components;

import helios.engine.spatial.components;
import helios.engine.rendering.common.components;
import helios.engine.rendering.renderTarget.components;
import helios.engine.rendering.shader.types;
import helios.engine.rendering.shader.components;
import helios.engine.rendering.texture.components;
import helios.engine.rendering.vertexInput.types;
import helios.engine.rendering.vertexInput.components;

import helios.engine.core.components;

import helios.opengl.types;
import helios.opengl.components;
import helios.core.log;

#define HELIOS_LOG_SCOPE "helios::opengl::OpenGLRenderDataResolver"
export namespace helios::opengl {


    template<typename TRenderHandles>
    class OpenGLRenderDataResolver {

    public:
        using RenderTargetHandle = typename TRenderHandles::RenderTargetHandle;
        using RenderPassHandle = typename TRenderHandles::RenderPassHandle;
        using ViewportHandle = typename TRenderHandles::ViewportHandle;
        using ShaderHandle = typename TRenderHandles::ShaderHandle;
        using TextureHandle = typename TRenderHandles::TextureHandle;
        using TextureSetHandle = typename TRenderHandles::TextureSetHandle;
        using MaterialHandle = typename TRenderHandles::MaterialHandle;
        using MeshHandle = typename TRenderHandles::MeshHandle;
        using CameraHandle = typename TRenderHandles::CameraHandle;
        using ShaderMappingHandle = typename TRenderHandles::ShaderMappingHandle;

        using TextureBindingsComponent = rendering::TextureBindingsComponent<TRenderHandles>;
        using ShaderMappingBindingComponent = engine::rendering::shader::components::ShaderMappingBindingComponent<ShaderMappingHandle>;

        using RenderTargetBindingComponent = rendering::RenderTargetBindingComponent<TRenderHandles>;

    private:
        template<typename THandle>
        using EntityManager = ecs::entity::EntityManager<THandle>;

        inline static const core::log::Logger& logger_ = core::log::LogManager::loggerForScope(
            HELIOS_LOG_SCOPE
        );

        template<typename TEntity>
        types::OpenGLClearColorData clearColorData(TEntity& entity) noexcept {

            types::OpenGLClearColorData clearColorData{};

            auto* colorComp = entity->template get<engine::core::components::ColorComponent>();
            auto* clearComp = entity->template get<engine::rendering::common::components::ClearComponent>();

            if (colorComp) {
                const auto clearColor = colorComp->value();
                clearColorData.color = {clearColor[0], clearColor[1], clearColor[2], clearColor[3]};
            }

            if (clearComp) {
                const auto clearFlags = std::to_underlying(clearComp->flags);
                clearColorData.clearFlags = clearFlags;
            }

            return clearColorData;
        }

        template<typename TEntity>
        [[nodiscard]] std::optional<types::OpenGLViewProjectionData> viewProjection(const TEntity& viewportEntity, ecs::entity::EntityWorld& ecsWorld) const noexcept {
            auto* cbc = viewportEntity.template get<
                engine::scene::components::CameraBindingComponent<TRenderHandles>
            >();
            if (!cbc) {
                logger_.once(viewportEntity.handle().raw()).error("Expected CameraBindingComponent on ViewportEntity, but couldn't find any.");
                return std::nullopt;
            }
            auto camera = ecsWorld.find(cbc->targetHandle());
            if (!camera) {
                logger_.once(viewportEntity.handle().raw()).error("Expected CameraEntity, but couldn't find any.");
                return std::nullopt;
            }

            auto* vm = camera->template get<engine::scene::components::ViewMatrixComponent>();
            if (!vm) {
                logger_.once(camera->handle().raw()).error("Expected ViewMatrixComponent, but couldn't find any.");
                return std::nullopt;
            }

            auto* pm = camera->template get<engine::scene::components::ProjectionMatrixComponent>();
            if (!pm) {
                logger_.once(camera->handle().raw()).error("Expected ProjectionMatrixComponent, but couldn't find any.");
                return std::nullopt;
            }

            return types::OpenGLViewProjectionData{
                vm->value(), pm->value()
            };
        }

    public:

        [[nodiscard]] std::optional<types::OpenGLRenderTargetData> resolveRenderTargetData(
            EntityManager<RenderTargetHandle>& renderTargetEntityManager,
            const RenderTargetHandle renderTargetHandle) noexcept {

            types::OpenGLRenderTargetData renderTargetData{};

            auto renderTargetEntity = renderTargetEntityManager.entity(renderTargetHandle);

            if (!renderTargetEntity) {
                logger_.error("Missing RenderTargetEntity for handle {0}.", renderTargetHandle.entityId());
                assert(renderTargetEntity && "Missing RenderTargetEntity for handle.");
                return std::nullopt;
            }

            auto renderTargetSize = renderTargetEntity->template get<engine::spatial::components::Size2DComponent>()->value();
            const auto renderTargetId = renderTargetEntity->template get<components::OpenGLRenderTargetIdComponent>()->value();

            renderTargetData.renderTargetId = renderTargetId;
            renderTargetData.renderTargetSize = {renderTargetSize[0], renderTargetSize[1]};
            renderTargetData.clearColorData = clearColorData(renderTargetEntity);

            return renderTargetData;
        }

        [[nodiscard]] std::optional<types::OpenGLViewportData> resolveViewportData(
            const ViewportHandle viewportHandle, ecs::entity::EntityWorld& ecsWorld) noexcept {

            types::OpenGLViewportData viewportData{};

            auto viewport = ecsWorld.find<ViewportHandle>(viewportHandle);

            if (!viewport) {
                logger_.error("Missing Viewport for handle {0}.", viewportHandle.entityId());
                assert(viewport && "Missing Viewport for handle.");
                return std::nullopt;
            }

            viewportData.viewProjectionData = viewProjection(*viewport, ecsWorld);

            auto bounds = viewport->template get<engine::spatial::components::RectComponent>()->value();
            viewportData.viewportBounds  = {bounds[0], bounds[1], bounds[2], bounds[3]};

            viewportData.clearColorData = clearColorData(viewport);

#if HELIOS_DEBUG
            viewportData.handleId = viewportHandle.raw();
#endif

            return viewportData;
        }

        [[nodiscard]] std::optional<types::OpenGLShaderData> resolveShaderData(
            const ShaderHandle shaderHandle, EntityManager<ShaderHandle>& entityManager) noexcept {

            types::OpenGLShaderData shaderData{};

            auto shaderEntity = entityManager.entity(shaderHandle);
            if (!shaderEntity) {
                logger_.error("ShaderEntity expected, but not found");
                assert(false && "ShaderEntity not found");
                return std::nullopt;
            }

            auto* openglShader = shaderEntity->template get<components::OpenGLShaderComponent<ShaderHandle>>();
            if (!openglShader) {
                logger_.error("OpenGLShader expected, but not found");
                assert(false && "OpenGLShader not found");
                return std::nullopt;
            }

            // read out the shaderMappingBinding and assign the raw value of the
            // handle to the shaderData. This will server for the compatibility check
            // of underlying meshes rendered with this shader.
            auto* shaderMappingBinding = shaderEntity->template get<ShaderMappingBindingComponent>();
            if (!shaderMappingBinding) {
                logger_.error("ShaderMappingBinding expected, but not found");
                assert(false && "ShaderMappingBinding not found");
                return std::nullopt;
            }

            shaderData.programId = openglShader->programId;

            using PassScope =engine::rendering::shader::types::UniformScope::Pass;
            using MaterialScope =engine::rendering::shader::types::UniformScope::Material;
            using DrawScope =engine::rendering::shader::types::UniformScope::Draw;

            auto* ulcPass = shaderEntity->template get<
                components::OpenGLUniformWriteOperationsComponent<PassScope>>();

            auto* ulcMaterial = shaderEntity->template get<
               components::OpenGLUniformWriteOperationsComponent<MaterialScope>>();

            auto* ulcDraw = shaderEntity->template get<
               components::OpenGLUniformWriteOperationsComponent<DrawScope>>();

            if (!ulcPass || !ulcMaterial || !ulcDraw) {
                 logger_.once(shaderHandle.raw()).debug("Scopes missing: {0}/{1}/{2}.", ulcPass ? "-" : "Pass", ulcMaterial ? "-" : "Material", ulcDraw ? "-" : "Draw");
            }

            if (ulcPass) {
                shaderData.passWriteOperations = ulcPass->operations;
            }
            if (ulcMaterial) {
                shaderData.materialWriteOperations = ulcMaterial->operations;
            }
            if (ulcDraw) {
                shaderData.drawWriteOperations = ulcDraw->operations;
            }


            return shaderData;
        }

        [[nodiscard]] std::optional<types::OpenGLTextureSetData> resolveTextureSetData(
            const TextureSetHandle textureSetHandle,
            EntityManager<TextureSetHandle>& textureSetEntityManager,
            EntityManager<TextureHandle>& entityManager,
            EntityManager<RenderTargetHandle>& renderTargetEntityManager
        ) noexcept {

            auto textureSetEntity = textureSetEntityManager.entity(textureSetHandle);
            if (!textureSetEntity) {
                logger_.error("TextureSetEntity expected, but not found");
                assert(false && "TextureSetEntity not found");
                return std::nullopt;
            }

            auto* textureBindingsComponent = textureSetEntity->template get<TextureBindingsComponent>();

            if (!textureBindingsComponent) {
                logger_.error("TextureBindingsComponent expected, but not found");
                assert(false && "TextureBindingsComponent not found");
                return std::nullopt;
            }


            types::OpenGLTextureSetData textureSetData{textureBindingsComponent->targetHandles().size()};

            for (auto textureHandle: textureBindingsComponent->targetHandles()) {

                auto textureEntity = entityManager.entity(textureHandle);
                if (!textureEntity) {
                    logger_.error("TextureEntity expected, but not found");
                    assert(false && "TextureEntity not found");
                    continue;
                }

                auto* openglTexture = textureEntity->template get<components::OpenGLTextureComponent>();
                const std::uint32_t textureId = openglTexture ? openglTexture->textureId : 0;

                if (!openglTexture) {
                    auto* fromRenderTargetCmp  = textureEntity->template get<RenderTargetBindingComponent>();
                    if (!fromRenderTargetCmp) {
                        logger_.error("OpenGLTexture or TextureFromRenderTargetComponent expected, but not found");
                        assert(false && "OpenGLTexture or TextureFromRenderTargetComponent not found");
                        return std::nullopt;
                    }
                    auto renderTargetEntity = renderTargetEntityManager.entity(fromRenderTargetCmp->targetHandle());
                    if (!renderTargetEntity) {
                        logger_.error("RenderTargetEntity expected, but not found");
                        assert(false && "RenderTargetEntity not found");
                        return std::nullopt;
                    }
                    auto* openGlRenderTargetCmp = renderTargetEntity->template get<components::OpenGLRenderTargetIdComponent>();
                    if (!openGlRenderTargetCmp) {
                        logger_.error("OpenGLRenderTargetIdComponent expected, but not found");
                        assert(false && "OpenGLRenderTargetIdComponent not found");
                        return std::nullopt;
                    }
                    textureSetData.addTextureData({textureId, openGlRenderTargetCmp->value()});
                } else {
                    textureSetData.addTextureData({textureId, 0});
                }
            }

            return textureSetData;
        }


        [[nodiscard]] std::optional<types::OpenGLMaterialData> resolveMaterialData(
            const MaterialHandle materialHandle, EntityManager<MaterialHandle>& entityManager) noexcept {

            types::OpenGLMaterialData materialData{};

            auto materialEntity = entityManager.entity(materialHandle);
            if (!materialEntity) {
                logger_.error("MaterialEntity expected, but not found");
                assert(false && "MaterialEntity not found");
                return std::nullopt;
            }

            if (auto* colorComponent = materialEntity->template get<engine::core::components::ColorComponent>()) {
                materialData.baseColor = colorComponent->value();
            }

            return materialData;
        }


        [[nodiscard]] std::optional<types::OpenGLMeshData> resolveMeshData(
            const MeshHandle meshHandle, EntityManager<MeshHandle>& entityManager) noexcept {

            types::OpenGLMeshData meshData{};

            auto meshEntity = entityManager.entity(meshHandle);
            if (!meshEntity) {
                logger_.error("MeshEntity expected, but not found");
                assert(false && "MeshEntity not found");
                return std::nullopt;
            }

            auto* openglMesh = meshEntity->template get<components::OpenGLMeshComponent>();
            if (!openglMesh) {
                logger_.error("OpenGLMesh expected, but not found");
                assert(false && "OpenGLMesh not found");
                return std::nullopt;
            }

            meshData = openglMesh->data;

            return meshData;
        }




    };
}

/**
 * @file OpenGLMeshUploadManager.ixx
 * @brief OpenGL manager that uploads mesh data and creates VAO/VBO/EBO objects.
 */
module;

#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <cassert>
#include <iostream>
#include <memory>
#include <ostream>
#include <ranges>
#include <unordered_map>
#include <vector>


export module helios.opengl.OpenGLMeshUploadManager;

import helios.core.log;
import helios.core.io;

import helios.engine.rendering.common.types.Vertex;
import helios.engine.rendering.mesh.commands;
import helios.engine.rendering.mesh.components;
import helios.engine.rendering.mesh.types;

import helios.engine.rendering.vertexInput.components;
import helios.engine.rendering.vertexInput.types;

import helios.engine.rendering.shader.components;
import helios.engine.rendering.shader.types;

import helios.ecs;

import helios.opengl.types;


import helios.opengl.components.OpenGLMeshComponent;
import helios.opengl.OpenGLEnumMapper;

using namespace helios::core::log;
using namespace helios::core::io;

using namespace helios::engine::rendering::mesh::commands;
using namespace helios::engine::rendering::mesh::components;
using namespace helios::engine::rendering::mesh;
using namespace helios::engine::rendering::mesh::types;
using namespace helios::engine::rendering::vertexInput::types;
using namespace helios::engine::rendering::mesh::commands;
using namespace helios::engine::rendering::common::types;
using namespace helios::opengl;
using namespace helios::opengl::components;
using namespace helios::ecs::common::concepts;
using namespace helios::ecs;

#define HELIOS_LOG_SCOPE "helios::opengl::OpenGLMeshUploadManager"
export namespace helios::opengl {

    /**
     * @brief Manager that consumes mesh-upload commands and performs OpenGL buffer setup.
     *
     * @tparam THandle Mesh handle type.
     */
    template<typename THandle, typename TRenderHandles>
    class OpenGLMeshUploadManager {

        using MeshEntity = ecs::entity::Entity<ecs::entity::EntityManager<THandle>>;
        using ShaderAttributeMappingsComponent = engine::rendering::shader::components::ShaderAttributeMappingsComponent;
        using VertexBufferLayoutComponent = engine::rendering::vertexInput::components::VertexBufferLayoutComponent;
        using VertexAttributeFormat = engine::rendering::vertexInput::types::VertexAttributeFormat;
        using ShaderAttributeMappings = engine::rendering::shader::types::ShaderAttributeMappings;

        /**
         * @brief Pending mesh handles queued for upload during `flush(...)`.
         */
        std::vector<THandle> meshHandles_;


        inline static const Logger& logger_ = LogManager::loggerForScope(HELIOS_LOG_SCOPE);


        /**
         * @brief Uploads one mesh to GPU buffers and configures vertex attributes.
         *
         * @param meshQueryResult
         * @param mesh Mesh entity containing upload request and mesh data.
         * @return `true` if upload succeeded, otherwise `false`.
         */
        [[nodiscard]] opengl::types::OpenGLMeshData upload(auto meshQueryResult) noexcept {

            auto [
                meshEntity,
                meshDataComponent,
                meshUploadRequestComponent,
                vertexBufferLayoutComponent,
                shaderMappingBindingComponent
            ] = *meshQueryResult;

            logger_.info("Uploading mesh data for MeshEntity {0}...", meshEntity.handle().entityId());

            auto& meshData = meshDataComponent->meshData;

            auto openglMesh = opengl::types::OpenGLMeshData{
                .vbo = 0,
                .ebo = 0,
                .indexCount = static_cast<uint32_t>(meshData.indices.size()),
                .primitiveType = OpenGLEnumMapper::toOpenGL(meshData.primitiveType)
            };

            const auto& vertexBufferLayout = vertexBufferLayoutComponent->vertexBufferLayout;

            glGenBuffers(1, &openglMesh.vbo);
            glGenBuffers(1, &openglMesh.ebo);

            // vertex buffer
            glBindBuffer(GL_ARRAY_BUFFER, openglMesh.vbo);
            glBufferData(
                GL_ARRAY_BUFFER,
                meshData.vertices.size() * sizeof(Vertex),
                &(meshData.vertices)[0],
                GL_STATIC_DRAW
            );

            // element buffer
            glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, openglMesh.ebo);
            glBufferData(
                GL_ELEMENT_ARRAY_BUFFER,
                meshData.indices.size() * sizeof(unsigned int),
                &(meshData.indices)[0],
                GL_STATIC_DRAW
            );

            glBindBuffer(GL_ARRAY_BUFFER, 0);
            return openglMesh;
        }

        using MeshQuery = entity::query::Query<
            typename TRenderHandles::MeshHandle,
            entity::ReadSet<
                MeshDataComponent,
                MeshUploadRequestComponent,
                VertexBufferLayoutComponent,
                engine::rendering::shader::components::ShaderMappingBindingComponent<
                    typename TRenderHandles::ShaderMappingHandle
                >
            >,
            entity::WriteSet<
                MeshUploadRequestComponent,
                MeshDataComponent,
                OpenGLMeshComponent,
                VertexBufferLayoutComponent
            >,
        entity::query::Filter<entity::query::IsActive>
        >;



        public:


        /**
         * @brief Uploads all queued meshes and clears processed queue entries.

         */
        bool execute(MeshQuery meshQuery)  noexcept {

            if (meshHandles_.empty()) {
                return true;
            }

            for (const auto& sourceHandle : meshHandles_) {

                auto meshResult = meshQuery.get(sourceHandle);
                if (!meshResult) {
                    logger_.error("Could not find mesh entity");
                    assert(false && "Could not find mesh entity");
                    continue;
                }

                auto [
                    meshEntity,
                    meshDataComponent,
                    meshUploadRequestComponent,
                    vertexBufferLayoutComponent,
                    shaderMappingBindingComponent
                ] = *meshResult;

                auto openGLMesh = upload(meshResult);

                meshEntity.template remove<MeshUploadRequestComponent>();
                meshEntity.template add<OpenGLMeshComponent>(std::move(openGLMesh));
            }

            meshHandles_.clear();

            return true;
        }

        /**
         * @brief Queues mesh handles from a batch upload command.
         *
         * @param command Batch command containing mesh handles to upload (consumed by value).
         * @return `true` when the command was accepted.
         */
        bool submit(MeshBatchUploadCommand<THandle>&& command)  noexcept {
            meshHandles_.reserve(meshHandles_.size() + command.meshHandles.size());

            for (const auto& meshHandle : command.meshHandles) {
                meshHandles_.push_back(std::move(meshHandle));
            }
            return true;
        }

        /**
         * @brief Registers mesh upload command handlers in the command registry.
         *
         * @param commandHandlerRegistry Registry used for command-handler registration.
         * @param managerRegistry
         */
        bool init(ecs::command::CommandHandlerRegistry& commandHandlerRegistry) noexcept {

            commandHandlerRegistry.template registerHandler<MeshBatchUploadCommand<THandle>>(*this);
            return true;
        }

        void reset() {
            /*intentionally left noop*/
        }

    };


}
/**
 * @file OpenGLAttributeBufferConfigurator.ixx
 * @brief Configures
 */
module;

#include <glad/gl.h>
#include <iostream>
#include <memory>
#include <ostream>
#include <ranges>


export module helios.opengl.OpenGLAttributeBufferConfigurator;

import helios.core.log;
import helios.core.io;

import helios.engine.rendering.common.types.Vertex;
import helios.engine.rendering.mesh.commands;
import helios.engine.rendering.mesh.components;
import helios.engine.rendering.mesh.types;

import helios.engine.rendering.vertexInput.components;
import helios.engine.rendering.vertexInput.types;
import helios.engine.rendering.vertexInput.AttributeBufferData;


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

#define HELIOS_LOG_SCOPE "helios::opengl::OpenGLAttributeBufferConfigurator"
export namespace helios::opengl {

    /**
     * @brief Manager that consumes mesh-upload commands and performs OpenGL buffer setup.
     *
     * @tparam THandle Mesh handle type.
     */
    class OpenGLAttributeBufferConfigurator {

        using ShaderAttributeMappingsComponent = engine::rendering::shader::components::ShaderAttributeMappingsComponent;
        using VertexBufferLayoutComponent = engine::rendering::vertexInput::components::VertexBufferLayoutComponent;
        using VertexAttributeFormat = VertexAttributeFormat;
        using ShaderAttributeMappings = engine::rendering::shader::types::ShaderAttributeMappings;
        using AttributeBufferData = engine::rendering::vertexInput::AttributeBufferData;

        using OpenGLMeshData = types::OpenGLMeshData;
        using OpenGLVaoData = types::OpenGLVaoData;

        using VoidEntityHandle = common::types::EntityHandle<>;

        inline static const Logger& logger_ = LogManager::loggerForScope(HELIOS_LOG_SCOPE);


        /**
         * @brief Configures OpenGL vertex attribute pointers from one layout component.
         *
         * @tparam TVertexInputRate Input-rate tag (`PerVertex` or `PerInstance`).
         * @param layoutComponent Attribute layout component to translate to OpenGL calls.
         */
        void configureBufferAttributes(
            const VertexBufferLayout* vertexBufferLayout,
            const ShaderAttributeMappings& shaderAttributeMappings
        ) noexcept {

            const auto& activeVertexAttributeLayouts = vertexBufferLayout->active();
            const auto& activeShaderAttributeMappings = shaderAttributeMappings.active();

            const auto& vertexAttributeLayoutItems = vertexBufferLayout->items();
            const auto& shaderAttributeMappingItems = shaderAttributeMappings.items();

            const auto stride = vertexBufferLayout->stride();
            const auto inputRate = vertexBufferLayout->inputRate();

            for (std::size_t idx = 0; idx < activeVertexAttributeLayouts.size(); idx++) {

                if (!activeVertexAttributeLayouts.test(idx) || !activeShaderAttributeMappings.test(idx)) {
                    logger_.warn( "Vertex attribute or Shader attribute {0} not active", idx);
                    continue;
                }

                const auto& vertexAttributeLayout = vertexAttributeLayoutItems[idx];
                const auto& shaderAttributeMapping = shaderAttributeMappingItems[idx];
                const auto vertexAttributeType = vertexAttributeLayout.attribute.type;
                const auto vertexAttributeFormat = VertexAttributeFormat::from(vertexAttributeType);

                for (std::uint32_t i = 0; i < vertexAttributeFormat.locationCount; i++) {
                    const auto attributeInShaderLocation = shaderAttributeMapping.location + i;

                    glEnableVertexAttribArray(attributeInShaderLocation);
                    glVertexAttribPointer(
                        attributeInShaderLocation,
                        vertexAttributeFormat.componentsPerLocation,
                        OpenGLEnumMapper::toOpenGLBaseType(vertexAttributeType),
                        GL_FALSE,
                        static_cast<GLsizei>(stride),
                        reinterpret_cast<void*>(vertexAttributeLayout.offset + (i * vertexAttributeFormat.locationStrideBytes))
                    );
                    glVertexAttribDivisor(
                        attributeInShaderLocation,
                        inputRate == VertexInputRate::PerInstance ? 1 : 0);
                }
            }

        }



        public:


        /**
         * @brief Uploads all queued meshes and clears processed queue entries.
         */
        types::OpenGLVaoData configure(const AttributeBufferData& attributeBufferData, const OpenGLMeshData openglMeshData)  noexcept {

            auto openglVaoData = types::OpenGLVaoData{
                .vao = 0,
                .instanceVbo = 0
            };

            const auto* vertexBufferLayout = attributeBufferData.vertexBufferLayout;
            const auto* instanceBufferLayout = attributeBufferData.instanceBufferLayout;

            glGenVertexArrays(1, &openglVaoData.vao);

            const bool usesInstancing = attributeBufferData.instanceBufferLayoutHandle.has_value();;

            if (usesInstancing) {
                glGenBuffers(1, &openglVaoData.instanceVbo);
            }

            glBindVertexArray(openglVaoData.vao);

            // vertex buffer
            glBindBuffer(GL_ARRAY_BUFFER, openglMeshData.vbo);
            // element buffer
            glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, openglMeshData.ebo);

            // per instance buffer
            configureBufferAttributes(vertexBufferLayout, *attributeBufferData.shaderAttributeMappings);

            if (usesInstancing) {
                glBindBuffer(GL_ARRAY_BUFFER, openglVaoData.instanceVbo);
                configureBufferAttributes(instanceBufferLayout, *attributeBufferData.shaderAttributeMappings);
            }

            glBindVertexArray(0);
            glBindBuffer(GL_ARRAY_BUFFER, 0);

            return openglVaoData;
        }


    };


}
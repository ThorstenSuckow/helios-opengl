/**
 * @file OpenGLVaoKey.ixx
 * @brief CompoundKey for identifying OpenGL VAO based on shader mapping, mesh (geometry data) and instance buffer layout.
 */
module;

#include <optional>
export module helios.opengl.types:OpenGLVaoKey;

import helios.engine.rendering.vertexInput.AttributeBufferData;
import helios.ecs.common.types;

export namespace helios::opengl::types {

    class OpenGLVaoKey {

        using VoidEntityHandle = helios::ecs::common::types::EntityHandle<>;
        using AttributeBufferData = helios::engine::rendering::vertexInput::AttributeBufferData;

        VoidEntityHandle meshHandle_;
        VoidEntityHandle shaderMappingHandle_;
        std::optional<VoidEntityHandle> instanceBufferLayoutHandle_ = std::nullopt;

    public:
        bool operator==(const OpenGLVaoKey& other) const = default;

        explicit OpenGLVaoKey(
            const VoidEntityHandle meshHandle,
            const VoidEntityHandle shaderMappingHandle,
            const std::optional<VoidEntityHandle> instanceBufferLayoutHandle = std::nullopt
        ) : meshHandle_(meshHandle),
            shaderMappingHandle_(shaderMappingHandle),
            instanceBufferLayoutHandle_(instanceBufferLayoutHandle) {}

        [[nodiscard]] const VoidEntityHandle& meshHandle() const noexcept {
            return meshHandle_;
        }

        [[nodiscard]] const VoidEntityHandle& shaderMappingHandle() const noexcept {
            return shaderMappingHandle_;
        }

        [[nodiscard]] const std::optional<VoidEntityHandle>& instanceBufferLayoutHandle() const noexcept {
            return instanceBufferLayoutHandle_;
        }
    };



};
module;

#include <cstdint>
#include <optional>

export module helios.opengl.types:OpenGLVaoData;

import :OpenGLMeshData;
import :OpenGLVaoKey;

export namespace helios::opengl::types {

    struct OpenGLVaoVersion {
        std::uint32_t meshVersion;
        std::uint32_t shaderMappingVersion;
        std::optional<std::uint32_t> instanceLayoutVersion;

        bool operator==(const OpenGLVaoVersion& other) const = default;

        static OpenGLVaoVersion from(const OpenGLVaoKey& key) {
            return OpenGLVaoVersion{
                .meshVersion = key.meshHandle().versionId(),
                .shaderMappingVersion = key.shaderMappingHandle().versionId(),
                .instanceLayoutVersion = key.instanceBufferLayoutHandle()
                ? std::optional<std::uint32_t>{key.instanceBufferLayoutHandle()->versionId()}
                : std::nullopt
            };
        }
    };

    struct OpenGLVaoData {

        std::uint32_t vao;
        std::uint32_t instanceVbo;
        OpenGLMeshData* meshData;

        OpenGLVaoVersion version;

        bool operator==(const OpenGLVaoData& other) const = default;
    };


}




/**
 * @file OpenGLVaoCache.ixx
 * @brief Cache for OpenGLVaoData, associated with Mesh, ShaderMapping and InstanceBufferLayout (if available).
 */
module;

#include <cstdint>
#include <vector>
#include <optional>
#include <cassert>

export module helios.opengl.OpenGLVaoCache;

import helios.opengl.types;
import helios.ecs.common.types;

export namespace helios::opengl {

    class OpenGLVaoCache {

        using OpenGLVaoData = types::OpenGLVaoData;
        using OpenGLVaoKey = types::OpenGLVaoKey;
        using OpenGLVaoVersion = types::OpenGLVaoVersion;

        using EntityId = helios::ecs::common::types::EntityId;
        using VersionId = helios::ecs::common::types::VersionId;

        std::vector<std::vector<std::vector<std::optional<OpenGLVaoData>>>> data_;

    public:

        [[nodiscard]] const OpenGLVaoData* get(const OpenGLVaoKey& key) {

            const auto meshId = key.meshHandle().entityId();
            const auto shaderMappingId = key.shaderMappingHandle().entityId();

            const bool usesInstanceLayout = key.instanceBufferLayoutHandle().has_value();

            const EntityId instanceLayoutId = usesInstanceLayout ? key.instanceBufferLayoutHandle()->entityId() + 1 : 0;

            if (data_.size() <= meshId ||
                data_[meshId].size() <= shaderMappingId) {
                return nullptr;
            }

            if (data_[meshId][shaderMappingId].size() <= instanceLayoutId) {
                return nullptr;
            }

            const auto& data = data_[meshId][shaderMappingId][instanceLayoutId];

            if (!data) {
                return nullptr;
            }

            if (data->version != OpenGLVaoVersion::from(key)) {
                return nullptr;
            }

            return &*data;
        }


        void set(const OpenGLVaoKey& key, OpenGLVaoData&& value) {

            const auto meshId = key.meshHandle().entityId();
            const auto shaderMappingId = key.shaderMappingHandle().entityId();

            const bool usesInstanceLayout = key.instanceBufferLayoutHandle().has_value();

            assert(OpenGLVaoVersion::from(key) == value.version && "Version mismatch between key and value");

            if (data_.size() <= meshId) {
                data_.resize(meshId + 1);
            }

            if (data_[meshId].size() <= shaderMappingId) {
                data_[meshId].resize(shaderMappingId + 1);
            }

            const EntityId instanceLayoutId = usesInstanceLayout ? key.instanceBufferLayoutHandle()->entityId() + 1 : 0;

            if (data_[meshId][shaderMappingId].size() <= instanceLayoutId) {
                data_[meshId][shaderMappingId].resize(instanceLayoutId + 1);
            }

            data_[meshId][shaderMappingId][instanceLayoutId] = std::move(value);
        }

    };



};
/**
 * @file OpenGLTextureData.ixx
 * @brief Data structure for OpenGL texture data.
 */
module;

#include <cstdint>
#include <vector>
#include <span>
#include <cassert>

export module helios.opengl.types:OpenGLTextureSetData;


export namespace helios::opengl::types {


    struct OpenGLTextureData {
        std::uint32_t textureId;
        std::uint32_t renderTargetId;
    };


    class OpenGLTextureSetData {

        std::vector<OpenGLTextureData> textureData_;
        std::size_t dataCount_ = 0;

    public:

        explicit OpenGLTextureSetData(const std::size_t dataCount_) :
        dataCount_(dataCount_)  {
            textureData_.reserve(dataCount_);
        }

        [[nodiscard]] std::span<const OpenGLTextureData> textureData() const noexcept {
            return textureData_;
        }

        void addTextureData(const OpenGLTextureData& data) noexcept {
            assert(dataCount_ > textureData_.size());
            textureData_.push_back(data);
        }


    };


}
/**
 * @file OpenGLRenderTargetManager.ixx
 * @brief OpenGL manager that assigns framebuffer ids to render targets.
 */
module;

#include <glad/gl.h>
#include <cassert>
#include <utility>
#include <vector>

export module helios.opengl.OpenGLRenderTargetManager;

import helios.core.log;
import helios.ecs;

import helios.opengl.commands.OpenGLAssignRenderTargetIdCommand;
import helios.opengl.components.OpenGLRenderTargetIdComponent;

import helios.engine.rendering.common.components;
import helios.engine.rendering.texture.components;

using namespace helios::core::log;
using namespace helios::opengl::commands;
using namespace helios::opengl::components;
using namespace helios::ecs;

#define HELIOS_LOG_SCOPE "helios::opengl::OpenGLRenderTargetManager"
export namespace helios::opengl {


    /**
     * @brief Manager for assigning opengl framebuffer ids to render targets.
     *
     * @details Takes care of producing framebuffer ids for default window render target and offscreen render targets.
     * Once ids where assigned, textures are queried for TextureFromRenderTargetComponents to update their specific
     * render target ids.
     *
     * @tparam TRenderHandles
     */
    template<typename TRenderHandles>
    class OpenGLRenderTargetManager {

        using RenderTargetHandle = typename TRenderHandles::RenderTargetHandle;
        using TextureHandle = typename TRenderHandles::TextureHandle;

        using RequestRenderTargetIdComponent = helios::engine::RequestRenderTargetIdComponent;
        using Command = OpenGLAssignRenderTargetIdCommand<typename TRenderHandles::RenderTargetHandle>;

        using TextureFromRenderTargetComponent = helios::rendering::TextureFromRenderTargetComponent<TRenderHandles>;

        /**
         * @brief Pending commands, processed in `execute(...)`.
         */
        std::vector<Command> commands_;

        inline static const Logger& logger_ = LogManager::loggerForScope(HELIOS_LOG_SCOPE);
    public:

        /**
         * @brief Assigns the default framebuffer id (0) to all queued render targets.
         */
        bool execute(
            ecs::entity::query::Query<
                TextureHandle,
                ecs::entity::ReadSet<TextureFromRenderTargetComponent>,
                ecs::entity::WriteSet<TextureFromRenderTargetComponent>,
                ecs::entity::query::Filter<ecs::entity::query::IsActive>
            > query,
            entity::EntityManager<RenderTargetHandle>& entityManager
        ) noexcept {

            if (commands_.empty()) {
                return true;
            }

            for (const auto& command : commands_) {
                auto renderTargetEntity = entityManager.entity(command.renderTargetHandle);

                if (!renderTargetEntity) {
                    logger_.error("Could not find render target entity");
                    assert(false && "Could not find render target entity");
                    continue;
                }

                if (command.isWindowRenderTarget) {
                    logger_.info("Assigning default framebuffer id (0) to window render target");
                     // idempotent: the same window may be requested in consecutive frames
                    renderTargetEntity->template add<OpenGLRenderTargetIdComponent>(0);
                } else {
                    std::uint32_t renderTargetIndex = 0;
                    glGenFramebuffers(1, &renderTargetIndex);
                    logger_.info("Assigning framebuffer id ({0}) to offscreen render target", renderTargetIndex);
                    // idempotent: the same window may be requested in consecutive frames
                    renderTargetEntity->template add<OpenGLRenderTargetIdComponent>(renderTargetIndex);
                }

                renderTargetEntity->template remove<RequestRenderTargetIdComponent>();
            }

            for (auto [textureEntity , textureFromRenderTarget] : query) {
                auto renderTargetHandle = textureFromRenderTarget->targetHandle();

                auto renderTargetEntity = entityManager.entity(renderTargetHandle);

                if (!renderTargetEntity) {
                    logger_.error("Could not find render target entity");
                    assert(false && "Could not find render target entity");
                    continue;
                }

                auto* cmp = renderTargetEntity->template get<OpenGLRenderTargetIdComponent>();
                if (!cmp) {
                    logger_.error("Could not find render target entity");
                    assert(false && "Could not find render target entity");
                    continue;
                }
                textureEntity.template track<TextureFromRenderTargetComponent>()->setRenderTargetId(
                    cmp->value()
                );
            }


            commands_.clear();
            return true;
        }

        /**
         * @brief Queues a command for processing in `execute(...)`.
         */
        bool submit(Command&& command) noexcept {
            commands_.push_back(std::move(command));
            return true;
        }

        /**
         * @brief Registers the command handler in the command registry.
         */
        bool init(ecs::command::CommandHandlerRegistry& commandHandlerRegistry) noexcept {
            commandHandlerRegistry.template registerHandler<Command>(*this);
            return true;
        }

        void reset() {
            /*intentionally left noop*/
        }

    };

}


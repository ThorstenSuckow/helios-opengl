/**
 * @file OpenGLAssignRenderTargetIdSystem.ixx
 * @brief System that requests OpenGL framebuffer ids for the render targets of windows being created.
 */
module;

export module helios.opengl.systems.OpenGLAssignRenderTargetIdSystem;

import helios.ecs.command;
import helios.ecs.entity.EntityWorld;
import helios.ecs.entity.QueryAccessSet;
import helios.ecs.entity.query.Query;

import helios.engine.platform.window.components.WindowCreateRequestComponent;
import helios.engine.rendering.common.components;
import helios.engine.rendering.renderTarget.components;
import helios.opengl.commands.OpenGLAssignRenderTargetIdCommand;

using namespace helios::engine::platform::window::components;
using namespace helios::opengl::commands;

export namespace helios::opengl::systems {


    template<typename TRenderHandles>
    class OpenGLAssignRenderTargetIdSystem {

        using RequestRenderTargetIdComponent = helios::rendering::RequestRenderTargetIdComponent;
        using RenderTargetHandle = typename TRenderHandles::RenderTargetHandle;

        template<typename TRead, typename TWrite, typename TFilter>
        using Query = ecs::entity::query::Query<RenderTargetHandle, TRead, TWrite, TFilter>;

        template<typename ... TReads>
        using Read = ecs::entity::ReadSet<TReads...>;

        template<typename ... TWrites>
        using Write = ecs::entity::WriteSet<TWrites...>;



    public:

        using CommandBuffer = ecs::command::TypedCommandBuffer<OpenGLAssignRenderTargetIdCommand<RenderTargetHandle>>;

        void update(
            Query<
                Read<RequestRenderTargetIdComponent>,
                Write<>,
                ecs::entity::query::Filter<ecs::entity::query::IsActive>
            > query,
            CommandBuffer& cmdBuffer
        ) noexcept {

            for (auto [entity, request] : query) {
                cmdBuffer.template add<OpenGLAssignRenderTargetIdCommand<RenderTargetHandle>>(
                    entity.handle(),
                    request->isWindowRenderTarget
                );
            }
        }

    };

}


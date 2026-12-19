/**
 * @file render_context.h
 * @brief Rendering dependency injection context
 */
#ifndef GEOMETRY_SANDBOX_CONFIG_RENDER_CONTEXT_H
#define GEOMETRY_SANDBOX_CONFIG_RENDER_CONTEXT_H

#include "config/bind.h"
#include "render/frustum_draw_service.h"
#include "render/graphics_device.h"
#include "render/mesh_instanced_draw_service.h"
#include "render/scene_default_renderer.h"
#include "render/scene_renderer.h"
#include "render/viewport_manager.h"

namespace gs::di
{
inline auto getRenderContext()
{
	return boost::di::make_injector(bind<render::ISceneRenderer, render::SceneRenderer>(),
									bind<render::IFrustumDrawService, render::FrustumDrawService>(),
									bind<render::IGraphicsDevice, render::GraphicsDevice>(),
									bind<render::IMeshInstancedDrawService, render::MeshInstancedDrawService>(),
									bind<render::IViewportManager, render::ViewportManager>());
}
}  // namespace gs::di
#endif	// GEOMETRY_SANDBOX_CONFIG_RENDER_CONTEXT_H

/**
 * @file sample_context.h
 * @brief Dolly zoom sample dependency injection context
 */
#ifndef GEOMETRY_SANDBOX_CAMERA_DOLLY_ZOOM_SAMPLE_CONTEXT_H
#define GEOMETRY_SANDBOX_CAMERA_DOLLY_ZOOM_SAMPLE_CONTEXT_H

#include "config/bind.h"
#include "config/configuration.h"
#include "render/frustum_draw_service.h"
#include "render/graphics_device.h"
#include "render/mesh_instanced_draw_service.h"
#include "render/scene_multicamera_renderer.h"
#include "render/scene_renderer.h"
#include "render/viewport_manager.h"

namespace gs
{
namespace
{
auto getSampleRenderContext()
{
	return boost::di::make_injector(bind<render::SceneRenderer>(),
									bind<render::ISceneRenderer, render::SceneMultiCameraRenderer>(),
									bind<render::IFrustumDrawService, render::FrustumDrawService>(),
									bind<render::IGraphicsDevice, render::GraphicsDevice>(),
									bind<render::IMeshInstancedDrawService, render::MeshInstancedDrawService>(),
									bind<render::IViewportManager, render::ViewportManager>());
}

auto& getSampleContext()
{
	static auto ctx = []()
	{
		auto injector	   = boost::di::make_injector(di::getPlatformContext(),
													  di::getCoreContext(),
													  di::getAnimationContext(),
													  di::getUIContext(),
													  di::getInteractionContext(),
													  di::getFeatureContext(),
													  getSampleRenderContext());

		Settings& settings = injector.create<Settings&>();
		settings		   = createDefaultSettings();
		return injector;
	}();

	return ctx;
}
}  // namespace
}  // namespace gs
#endif	// GEOMETRY_SANDBOX_CAMERA_DOLLY_ZOOM_SAMPLE_CONTEXT_H

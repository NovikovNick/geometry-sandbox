/**
 * @file scene_renderer.h
 * @brief Manages all specific services a managers to render
 * @author MetalHeart
 */
#ifndef GEOMETRY_SANDBOX_RENDER_FACADE_H
#define GEOMETRY_SANDBOX_RENDER_FACADE_H

#include "core/base_app_component.h"
#include "core/ecs.h"
#include "core/types.h"

#include "raylib.h"

#include <functional>
#include <memory>

namespace gs
{
class IResourceManager;
class IUIManager;
class IUIStateManager;
class IJobManager;
class ITranslateGizmoRenderService;

/** @brief Contains services and managers for rendering */
namespace render
{
class IViewportManager;
class IMeshInstancedDrawService;
class IFrustumDrawService;
class IGraphicsDevice;

/** @brief facade for all rendering */
class ISceneRenderer
{
  public:
	virtual void render()								  = 0;
	virtual void onRender(std::function<void()> callback) = 0;
	virtual ~ISceneRenderer()							  = default;
};

/**
 * @brief Manages all specific services a managers to render
 *
 * @todo pointTransforms_ and pointColors_ is a TMP solution. They should be in moved to ecs after implemented rotation
 */
class SceneRenderer : public BaseAppComponent, public ISceneRenderer
{
	std::shared_ptr<ecs::Registry> registry_;
	std::shared_ptr<IResourceManager> resourceManager_;
	std::shared_ptr<IUIManager> uiManager_;
	std::shared_ptr<IUIStateManager> uiStateManager_;
	std::shared_ptr<ITranslateGizmoRenderService> translateGizmoRenderer_;
	std::shared_ptr<IGraphicsDevice> graphic_;
	std::shared_ptr<IViewportManager> viewportManager_;
	std::shared_ptr<IMeshInstancedDrawService> meshInstancing_;
	std::shared_ptr<IFrustumDrawService> frustumDrawer_;
	std::shared_ptr<IJobManager> jobManager_;

	std::vector<Mat4> instancingTransformsBuffer_;
	std::vector<Color> instancingColorsBuffer_;

	std::function<void()> onRenderCallback_;

	ResourceId antiAliasingShaderId_{};
	ResourceId pointModelId_{};

  public:
	SceneRenderer(const std::shared_ptr<Settings>&,
				  const std::shared_ptr<ILogManager>&,
				  const std::shared_ptr<ecs::Registry>&,
				  const std::shared_ptr<IResourceManager>&,
				  const std::shared_ptr<IUIManager>&,
				  const std::shared_ptr<IUIStateManager>&,
				  const std::shared_ptr<ITranslateGizmoRenderService>&,
				  const std::shared_ptr<IGraphicsDevice>&,
				  const std::shared_ptr<IViewportManager>&,
				  const std::shared_ptr<IMeshInstancedDrawService>&,
				  const std::shared_ptr<IFrustumDrawService>&,
				  const std::shared_ptr<IJobManager>&);

	virtual void render() override;
	virtual void onRender(std::function<void()> callback) override { onRenderCallback_ = callback; }

  private:
	void drawScene(const Camera&);
	void setupCamera(const Camera&);
	void updateViewports();
	void updateCursorType();
	void debug();
};
}  // namespace render

}  // namespace gs
#endif	// GEOMETRY_SANDBOX_RENDER_FACADE_H

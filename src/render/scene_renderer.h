/**
 * @file scene_renderer.h
 * @brief Manages all specific services a managers to render
 * @author MetalHeart
 */
#ifndef GEOMETRY_SANDBOX_SCENE_RENDERER_H
#define GEOMETRY_SANDBOX_SCENE_RENDERER_H

#include <functional>

namespace gs::render
{

/** @brief facade for all rendering */
class ISceneRenderer
{
  public:
	virtual void render()								  = 0;
	virtual void onRender(std::function<void()> callback) = 0;
	virtual ~ISceneRenderer()							  = default;
};

}  // namespace gs::render
#endif	// GEOMETRY_SANDBOX_SCENE_RENDERER_H

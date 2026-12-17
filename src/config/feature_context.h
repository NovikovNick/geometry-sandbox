/**
 * @file feature_context.h
 * @brief Feature dependency injection context
 */
#ifndef GEOMETRY_SANDBOX_CONFIG_FEATURE_CONTEXT_H
#define GEOMETRY_SANDBOX_CONFIG_FEATURE_CONTEXT_H

#include "config/bind.h"
#include "feature/camera_idle_rotation_manager.h"
#include "feature/ortho_projection_view_manager.h"

namespace gs::di
{
inline auto getFeatureContext()
{
	return boost::di::make_injector(bind<ICameraIdleRotationManager, CameraIdleRotationAnimationManager>(),
									bind<IOrthoProjectionViewManager, OrthoProjectionViewManager>());
}
}  // namespace gs::di
#endif	// GEOMETRY_SANDBOX_CONFIG_FEATURE_CONTEXT_H

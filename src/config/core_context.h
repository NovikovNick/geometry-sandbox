/**
 * @file core_context.h
 * @brief Core dependency injection context
 */
#ifndef GEOMETRY_SANDBOX_CONFIG_CORE_CONTEXT_H
#define GEOMETRY_SANDBOX_CONFIG_CORE_CONTEXT_H

#include "config/bind.h"
#include "core/application.h"
#include "core/camera_controller_service.h"
#include "core/camera_service.h"
#include "core/ecs.h"
#include "core/input_manager.h"
#include "core/job_manager.h"
#include "core/log_manager.h"
#include "core/resource_manager.h"
#include "core/scene_service.h"
#include "core/settings.h"

namespace gs::di
{
inline auto getCoreContext()
{
	return boost::di::make_injector(bind<Settings>(),
									bind<Application>(),
									bind<ecs::Registry>(),
									bind<IInputManager, InputManager>(),
									bind<IResourceManager, ResourceManager>(),
									bind<ICameraService, CameraService>(),
									bind<ICameraControllerService, CameraControllerService>(),
									bind<ISceneService, SceneService>(),
									bind<IJobManager, JobManager>(),
									bind<ILogManager, LogManager>());
}
}  // namespace gs::di
#endif	// GEOMETRY_SANDBOX_CONFIG_CORE_CONTEXT_H

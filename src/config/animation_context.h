/**
 * @file animation_context.h
 * @brief Animation dependency injection context
 */
#ifndef GEOMETRY_SANDBOX_CONFIG_ANIMATION_CONTEXT_H
#define GEOMETRY_SANDBOX_CONFIG_ANIMATION_CONTEXT_H

#include "animation/manager.h"
#include "animation/player_manager.h"
#include "animation/service.h"
#include "config/bind.h"

namespace gs::di
{
inline auto getAnimationContext()
{
	return boost::di::make_injector(bind<animation::IManager, animation::Manager>(),
									bind<animation::IService, animation::Service>(),
									bind<animation::IPlayerManager, animation::PlayerManager>());
}
}  // namespace gs::di
#endif	// GEOMETRY_SANDBOX_CONFIG_ANIMATION_CONTEXT_H

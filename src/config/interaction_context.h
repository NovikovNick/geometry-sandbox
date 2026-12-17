/**
 * @file interaction_context.h
 * @brief Interaction dependency injection context
 */
#ifndef GEOMETRY_SANDBOX_CONFIG_INTERACTION_CONTEXT_H
#define GEOMETRY_SANDBOX_CONFIG_INTERACTION_CONTEXT_H

#include "config/bind.h"
#include "interaction/service.h"
#include "interaction/translate_gizmo.h"

namespace gs::di
{
inline auto getInteractionContext()
{
	return boost::di::make_injector(bind<IInteractionService, InteractionService>(),
									bind<ITranslateGizmoUpdateService, TranslateGizmoUpdateService>(),
									bind<ITranslateGizmoRenderService, TranslateGizmoRenderService>());
}
}  // namespace gs::di
#endif	// GEOMETRY_SANDBOX_CONFIG_INTERACTION_CONTEXT_H

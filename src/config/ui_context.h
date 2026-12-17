/**
 * @file ui_context.h
 * @brief UI dependency injection context
 */
#ifndef GEOMETRY_SANDBOX_CONFIG_UI_CONTEXT_H
#define GEOMETRY_SANDBOX_CONFIG_UI_CONTEXT_H

#include "config/bind.h"
#include "ui/manager.h"
#include "ui/service.h"
#include "ui/state_manager.h"

namespace gs::di
{
inline auto getUIContext()
{
	return boost::di::make_injector(bind<IUIManager, UIManager>(),
									bind<IUIStateManager, UIStateManager>(),
									bind<IUIService, UIService>());
}
}  // namespace gs::di
#endif	// GEOMETRY_SANDBOX_CONFIG_UI_CONTEXT_H

#ifndef GEOMETRY_SANDBOX_WEB_WINDOW_MANAGER_H
#define GEOMETRY_SANDBOX_WEB_WINDOW_MANAGER_H

#include "core/base_app_component.h"
#include "core/window_manager.h"

#include <functional>
#include <vector>

namespace gs
{

/** @brief IWindowManager implementation for web platform */
class WebWindowManager : public BaseManager, public IWindowManager
{
	std::vector<OnResizeCallback> onResizeCallbacks_;
	std::vector<OnCloseCallback> onCloseCallbacks_;

  public:
	using BaseManager::BaseManager;

	virtual void initWindow() override;
	virtual void tick() override;
	virtual void onClose(OnCloseCallback&&) override;
	virtual void onResize(OnResizeCallback&&) override;
	virtual ~WebWindowManager() override;
};
}  // namespace gs

#endif	// GEOMETRY_SANDBOX_WEB_WINDOW_MANAGER_H

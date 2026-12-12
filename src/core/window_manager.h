/**
 * @file window_manager.h
 * @brief Provides methods for window initialization and callbacks
 * @author MetalHeart
 */
#ifndef GEOMETRY_SANDBOX_WINDOW_MANAGER_H
#define GEOMETRY_SANDBOX_WINDOW_MANAGER_H

#include <functional>

namespace gs
{
/** @brief Provides methods for window initialization and callbacks */
class IWindowManager
{
  public:
	using OnResizeCallback					  = std::function<void(int, int)>;
	using OnCloseCallback					  = std::function<void()>;

	virtual void initWindow()				  = 0;
	virtual void tick()						  = 0;
	virtual void onClose(OnCloseCallback&&)	  = 0;
	virtual void onResize(OnResizeCallback&&) = 0;
	virtual ~IWindowManager()				  = default;
};
}  // namespace gs

#endif	// GEOMETRY_SANDBOX_WINDOW_MANAGER_H

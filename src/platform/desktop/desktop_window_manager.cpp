#include "desktop_window_manager.h"

#include "core/log_manager.h"
#include "core/settings.h"

#include "raylib.h"
#include "rlImGui.h"
#include "rlgl.h"

#include <utility>

namespace gs
{
void DesktopWindowManager::initWindow()
{
	log_->log("DesktopWindowManager initWindow");

	unsigned flags = FLAG_WINDOW_RESIZABLE;
	flags |= settings_->fullscreen ? FLAG_FULLSCREEN_MODE : 0;
	flags |= settings_->multiSampleAntiAliasing4X ? FLAG_MSAA_4X_HINT : 0;
	flags |= settings_->vSync ? FLAG_VSYNC_HINT : 0;

	SetConfigFlags(flags);
	InitWindow(settings_->width, settings_->height, settings_->title.data());

	rlImGuiSetup(true);
}

void DesktopWindowManager::tick()
{
	if (WindowShouldClose())
	{
		for (auto& callback : onCloseCallbacks_)
		{
			callback();
		}
	}

	if (IsWindowResized())
	{
		for (auto& callback : onResizeCallbacks_)
		{
			callback(GetScreenWidth(), GetScreenHeight());
		}
	}
}

void DesktopWindowManager::onClose(OnCloseCallback&& callback)
{
	onCloseCallbacks_.push_back(std::move(callback));
}

void DesktopWindowManager::onResize(OnResizeCallback&& callback)
{
	onResizeCallbacks_.push_back(std::move(callback));
}

DesktopWindowManager::~DesktopWindowManager()
{
	rlImGuiShutdown();
	CloseWindow();
}
}  // namespace gs

#include "platform/web/web_window_manager.h"

#include "core/settings.h"

#include "raylib.h"
#include "rlImGui.h"
#include "rlgl.h"

#include <utility>

#include <emscripten/emscripten.h>
#include <emscripten/html5.h>

namespace
{
EM_BOOL onWebResize(int eventType, const EmscriptenUiEvent* uiEvent, void* userData)
{
	int width  = (int)uiEvent->windowInnerWidth;
	int height = (int)uiEvent->windowInnerHeight;
	SetWindowSize(width, height);  // Tells Raylib to update its internal screen size
	return EM_TRUE;
}
}  // namespace
namespace gs
{
void WebWindowManager::initWindow()
{
	unsigned flags = FLAG_WINDOW_RESIZABLE;

	SetConfigFlags(flags);
	InitWindow(settings_->width, settings_->height, settings_->title.data());

	double width, height;
	emscripten_get_element_css_size("#canvas", &width, &height);
	emscripten_set_resize_callback(EMSCRIPTEN_EVENT_TARGET_WINDOW, nullptr, EM_FALSE, onWebResize);
	SetWindowSize(width, height);

	rlImGuiSetup(true);
}

void WebWindowManager::tick()
{
	if (IsWindowResized())
	{
		for (auto& callback : onResizeCallbacks_)
		{
			callback(GetScreenWidth(), GetScreenHeight());
		}
	}
}

void WebWindowManager::onClose(OnCloseCallback&& callback)
{
	onCloseCallbacks_.push_back(std::move(callback));
}

void WebWindowManager::onResize(OnResizeCallback&& callback)
{
	onResizeCallbacks_.push_back(std::move(callback));
}

WebWindowManager::~WebWindowManager()
{
	rlImGuiShutdown();
	CloseWindow();
}
}  // namespace gs

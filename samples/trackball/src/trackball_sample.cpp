/**
 * @file trackball_sample.cpp
 * @brief Interactive virtual trackball rotation sample
 */
#include "trackball_sample.h"

#include "core/application.h"
#include "core/configuration.h"
#include "core/math.h"
#include "core/types.h"
#include "render/facade.h"
#include "render/low_level_service.h"
#include "ui/manager.h"
#include "ui/state_manager.h"

#include "imgui.h"

#include <algorithm>
#include <chrono>
#include <cmath>

namespace gs
{
namespace
{
struct Trackball
{
	Quat orientation   = Quat::Identity();
	Vec3 previousPoint = Vec3::UnitZ();
};

Vec3 projectToTrackball(const ImVec2& cursor, const ImVec2& center, float radius)
{
	const float x				= (cursor.x - center.x) / radius;
	const float y				= (center.y - cursor.y) / radius;
	const float distanceSquared = x * x + y * y;
	const float z				= distanceSquared <= 0.5F ? std::sqrt(1.0F - distanceSquared) : 0.5F / std::sqrt(distanceSquared);
	return Vec3{x, y, z}.normalized();
}

void rotateTrackball(Trackball& trackball, const Vec3& currentPoint)
{
	const Quat delta		= Quat::FromTwoVectors(currentPoint, trackball.previousPoint);
	trackball.orientation	= (delta * trackball.orientation).normalized();
	trackball.previousPoint = currentPoint;
}

void drawTrackballControl(Trackball& trackball)
{
	ImGui::TextWrapped("Drag inside the virtual trackball to rotate the axes.");
	ImGui::InvisibleButton("##trackball", ImVec2{190.0F, 190.0F}, ImGuiButtonFlags_MouseButtonLeft);

	const ImVec2 rectMin = ImGui::GetItemRectMin();
	const ImVec2 rectMax = ImGui::GetItemRectMax();
	const ImVec2 center{(rectMin.x + rectMax.x) * 0.5F, (rectMin.y + rectMax.y) * 0.5F};
	const float radius	 = std::min(rectMax.x - rectMin.x, rectMax.y - rectMin.y) * 0.46F;
	ImDrawList* drawList = ImGui::GetWindowDrawList();
	drawList->AddCircle(center, radius, IM_COL32(210, 210, 210, 255), 64, 2.0F);
	drawList->AddLine(ImVec2{center.x - radius, center.y}, ImVec2{center.x + radius, center.y}, IM_COL32(90, 90, 90, 255));
	drawList->AddLine(ImVec2{center.x, center.y - radius}, ImVec2{center.x, center.y + radius}, IM_COL32(90, 90, 90, 255));

	if (ImGui::IsItemActive() && ImGui::IsMouseDown(ImGuiMouseButton_Left))
	{
		const ImVec2 cursor		= ImGui::GetIO().MousePos;
		const Vec3 currentPoint = projectToTrackball(cursor, center, radius);
		if (ImGui::IsMouseClicked(ImGuiMouseButton_Left))
		{
			trackball.previousPoint = currentPoint;
		}
		else
		{
			rotateTrackball(trackball, currentPoint);
		}

		drawList->AddCircleFilled(cursor, 4.0F, IM_COL32(255, 220, 40, 255));
	}

	if (ImGui::Button("Reset rotation"))
	{
		trackball.orientation = Quat::Identity();
	}
}

void setupScene(Trackball& trackball)
{
	auto& context		= di::getContext();
	auto& camera		= context.create<IUIStateManager&>().getState().cameras[0];
	auto& cameraService = context.create<ICameraService&>();
	auto& renderer		= context.create<render::IFacade&>();
	auto& graphics		= context.create<render::ILowLevelService&>();
	auto& settings		= context.create<Settings&>();
	auto& uiManager		= context.create<IUIManager&>();

	camera.position		= Vec3{3.0F, 3.0F, 5.0F};
	cameraService.lookAt(camera, Vec3::Zero());

	renderer.onRender(
		[&]
		{
			const Vec3 origin	   = Vec3::Zero();
			const float axisLength = 1.5F;
			const auto& rotation   = trackball.orientation;
			graphics.drawSphereWires(origin, Color{150.0F, 150.0F, 150.0F, 180.0F}, 1.0F);
			graphics.drawLine(origin, Vec3::UnitX(), settings.lineThickness * 0.5F, Color{100.0F, 100.0F, 100.0F, 255.0F});
			graphics.drawLine(origin, Vec3::UnitY(), settings.lineThickness * 0.5F, Color{100.0F, 100.0F, 100.0F, 255.0F});
			graphics.drawLine(origin, Vec3::UnitZ(), settings.lineThickness * 0.5F, Color{100.0F, 100.0F, 100.0F, 255.0F});
			graphics.drawArrow(origin,
							   rotation * Vec3::UnitX() * axisLength,
							   settings.lineThickness,
							   Color::red(),
							   settings.gizmoArrowSize);
			graphics.drawArrow(origin,
							   rotation * Vec3::UnitY() * axisLength,
							   settings.lineThickness,
							   Color::green(),
							   settings.gizmoArrowSize);
			graphics.drawArrow(origin,
							   rotation * Vec3::UnitZ() * axisLength,
							   settings.lineThickness,
							   Color::blue(),
							   settings.gizmoArrowSize);
		});

	uiManager.onDetailsViewDraw([&] { drawTrackballControl(trackball); });
}

Application& getApp()
{
	static auto instance = di::getContext().create<Application>();
	return instance;
}
}  // namespace

void init()
{
	static Trackball trackball;
	setupScene(trackball);
}

void drawNextFrame()
{
	static Timepoint previous	= Clock::now();
	const Timepoint now			= Clock::now();
	const Nanoseconds timeDelta = now - previous;
	previous					= now;
	getApp().drawNextFrame(timeDelta);
}

void startInfiniteLoop()
{
	getApp().run();
}
}  // namespace gs

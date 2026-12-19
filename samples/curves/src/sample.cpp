
#include "sample.h"
#include "curve_math.h"

#include "config/configuration.h"
#include "core/application.h"
#include "core/camera_controller_service.h"
#include "core/ecs.h"
#include "core/input_manager.h"
#include "core/scene_service.h"
#include "core/settings.h"
#include "feature/camera_idle_rotation_manager.h"
#include "render/graphics_device.h"
#include "ui/manager.h"
#include "ui/state_manager.h"
#include "ui/ui.h"

#include "imgui.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <numbers>
#include <vector>

namespace gs
{
namespace
{

enum class CurveKind
{
	Bezier,
	BSpline,
	NURBS,
	CatmullRom,
	Hermite
};

struct Parameters
{
	CurveKind kind = CurveKind::NURBS;

	std::vector<ecs::Entity> entities;

	std::vector<Vec3> points{{-2.0F, 0.0F, 0.0F}, {-1.0F, 2.0F, 0.0F}, {1.0F, -1.0F, 0.0F}, {2.0F, 1.0F, 0.0F}, {3.0F, 0.0F, 0.0F}};

	std::vector<float> weights{1.0F, 1.0F, 1.0F, 1.0F, 1.0F};

	int degree				  = 4;
	int segments			  = 32;

	float parameter			  = 0.5F;

	bool isPerspective		  = false;
	bool showControlPolygon	  = true;
	bool showFrame			  = true;
	bool showOsculatingCircle = true;
	bool showOsculatingPlane  = true;

	float vectorScale		  = 0.6F;

	curves::Spline spline;
};

void rebuildSpline(Parameters& params)
{
	params.spline.controlPoints = params.points;

	params.spline.degree		= std::clamp(params.degree, 1, std::max(1, static_cast<int>(params.points.size()) - 1));

	params.spline.knots			= curves::makeClampedUniformKnots(params.points.size(), params.spline.degree);

	if (params.kind == CurveKind::NURBS)
		params.spline.weights = params.weights;
	else
		params.spline.weights.clear();

	if (params.spline.weights.size() != params.points.size()) params.spline.weights.assign(params.points.size(), 1.0F);
}

Vec3 evaluateCurve(const Parameters& params, float u)
{
	const auto& points = params.points;

	if (points.empty()) return Vec3::Zero();

	switch (params.kind)
	{
		case CurveKind::Bezier: return curves::evaluateBezier(points, u);

		case CurveKind::BSpline:
		case CurveKind::NURBS:
		{
			const float knotU = params.spline.domainStart() + u * (params.spline.domainEnd() - params.spline.domainStart());

			return curves::evaluateSpline(params.spline, knotU);
		}

		case CurveKind::Hermite:
		{
			if (points.size() < 2) return points.front();

			return curves::evaluateHermite(points[0],
										   (points[1] - points[0]) * 1.5F,
										   points.back(),
										   (points.back() - points[points.size() - 2]) * 1.5F,
										   u);
		}

		case CurveKind::CatmullRom:
		{
			if (points.size() < 4) return curves::evaluateBezier(points, u);

			const float x = u * static_cast<float>(points.size() - 3);

			const int i	  = std::min(static_cast<int>(x), static_cast<int>(points.size()) - 4);

			return curves::evaluateCatmullRom(points[i], points[i + 1], points[i + 2], points[i + 3], x - static_cast<float>(i));
		}
	}

	return Vec3::Zero();
}

void setupScene(Parameters& params)
{
	auto& ctx			   = di::getContext();
	auto& uiState		   = ctx.create<IUIStateManager&>();
	auto& renderer		   = ctx.create<render::ISceneRenderer&>();
	auto& graphic		   = ctx.create<render::IGraphicsDevice&>();
	auto& settings		   = ctx.create<Settings&>();
	auto& cameraService	   = ctx.create<ICameraService&>();
	auto& cameraController = ctx.create<ICameraControllerService&>();

	auto& camera		   = uiState.getState().cameras[0];

	camera.position		   = Vec3{2.0F, 2.0F, 10.0F};

	cameraService.lookAt(camera, Vec3{2.0F, 2.0F, 0.0F});

	settings.showCursorRay = false;

	rebuildSpline(params);

	renderer.onRender(
		[&]
		{
			camera.perspective = params.isPerspective;
			camera.fovY		   = params.isPerspective ? 60.0F : 150.0F;
			cameraController.setControllerType(params.isPerspective ? CameraControllerType::Free : CameraControllerType::Orbit);

			const float thickness = settings.lineThickness;

			const float arrowSize = settings.gizmoArrowSize;

			// Control polygon
			if (params.showControlPolygon && params.points.size() > 1)
			{
				for (std::size_t i = 1; i < params.points.size(); ++i)
				{
					graphic.drawLine(params.points[i - 1], params.points[i], thickness * 0.5F, Color::gray());
				}
			}

			// Curve
			Vec3 previous = evaluateCurve(params, 0.0F);

			for (int i = 1; i <= params.segments; ++i)
			{
				const float u	   = static_cast<float>(i) / params.segments;

				const Vec3 current = evaluateCurve(params, u);

				graphic.drawLine(previous, current, thickness, Color::white());

				previous = current;
			}

			// Current parameter point
			const float u		 = std::clamp(params.parameter, 0.001F, 0.999F);

			const auto evaluator = [&](float x) { return evaluateCurve(params, std::clamp(x, 0.0F, 1.0F)); };

			const auto sample	 = curves::sampleNumerically(evaluator, u, 0.0F, 1.0F);

			const auto frame	 = curves::differentialFrame(sample);

			graphic.drawPoint(sample.position, Color::yellow(), 0.09F);

			if (!params.showFrame || !frame.regular) return;

			// Tangent T
			graphic.drawArrow(sample.position,
							  sample.position + frame.tangent * params.vectorScale,
							  thickness,
							  Color::yellow(),
							  arrowSize);

			if (frame.definedNormal)
			{
				// Normal N
				graphic.drawArrow(sample.position,
								  sample.position + frame.normal * params.vectorScale,
								  thickness,
								  Color::green(),
								  arrowSize);

				// Binormal B
				graphic.drawArrow(sample.position,
								  sample.position + frame.binormal * params.vectorScale,
								  thickness,
								  Color::red(),
								  arrowSize);
			}

			// Osculating circle
			if (params.showOsculatingCircle && frame.definedNormal && std::isfinite(frame.radiusOfCurvature) &&
				frame.radiusOfCurvature < 1000.0F)
			{
				const Vec3 center = frame.osculatingCenter;

				const Vec3 n	  = frame.normal;

				const Vec3 t	  = frame.tangent;

				Vec3 last		  = center + n * frame.radiusOfCurvature;

				for (int i = 1; i <= 64; ++i)
				{
					const float angle  = 2.0F * std::numbers::pi_v<float> * static_cast<float>(i) / 64.0F;

					const Vec3 current = center + frame.radiusOfCurvature * (n * std::cos(angle) + t * std::sin(angle));

					graphic.drawLine(last, current, thickness * 0.65F, Color::cyan());

					last = current;
				}

				graphic.drawLine(sample.position, center, thickness * 0.6F, Color::cyan());
			}

			// Osculating plane
			if (params.showOsculatingPlane && frame.definedNormal)
			{
				const float r = 0.45F;

				const Vec3 a  = sample.position - frame.tangent * r - frame.normal * r;

				const Vec3 b  = sample.position + frame.tangent * r - frame.normal * r;

				const Vec3 c  = sample.position + frame.tangent * r + frame.normal * r;

				const Vec3 d  = sample.position - frame.tangent * r + frame.normal * r;

				graphic.drawLine(a, b, thickness, Color::blue());
				graphic.drawLine(b, c, thickness, Color::blue());
				graphic.drawLine(c, d, thickness, Color::blue());
				graphic.drawLine(d, a, thickness, Color::blue());
			}
		});
}

void setupInteractionLogic(Parameters& params)
{
	auto& ctx							   = di::getContext();
	auto& registry						   = ctx.create<ecs::Registry&>();
	auto& sceneService					   = ctx.create<ISceneService&>();

	constexpr float kObjectCollisionRadius = 0.05F;

	for (int i = 0; i < params.points.size(); ++i)
	{
		const auto entity = registry.create();
		registry.emplace<ecs::component::Radius>(entity, kObjectCollisionRadius);
		registry.emplace<ecs::component::MainColor>(entity, Color::yellow());
		registry.emplace<ecs::component::Position>(entity, params.points[i]);

		registry.emplace<ecs::component::SphereCollider>(entity, kObjectCollisionRadius);

		registry.emplace<ecs::component::OnTranslateCallback>(entity,
															  [&, entity, i](Vec3 position)
															  {
																  params.points[i] = position;
																  sceneService.setPosition(entity, position);

																  rebuildSpline(params);
															  });

		params.entities.push_back(entity);
	}
}

void setupUI(Parameters& params)
{
	auto& uiManager = di::getContext().create<IUIManager&>();

	uiManager.onDetailsViewDraw(
		[&]
		{
			bool changed = false;

			{
				static const char* names[] = {"Bezier", "B-spline", "NURBS", "Catmull-Rom", "Hermite"};
				int kind				   = static_cast<int>(params.kind);
				if (ImGui::Combo("Curve type", &kind, names, 5))
				{
					params.kind = static_cast<CurveKind>(kind);

					changed		= true;
				}
			}

			{
				static const char* names[] = {"2d", "3d"};
				int kind				   = static_cast<int>(params.isPerspective);
				if (ImGui::Combo("Projection", &kind, names, 2))
				{
					params.isPerspective = static_cast<bool>(kind);
					changed				 = true;
				}
			}

			changed |= ImGui::SliderInt("Degree", &params.degree, 1, std::max(1, static_cast<int>(params.points.size()) - 1));

			changed |= ImGui::SliderInt("Segments", &params.segments, 8, 256);

			changed |= ImGui::SliderFloat("Parameter", &params.parameter, 0.0F, 1.0F);

			ImGui::Checkbox("Control polygon", &params.showControlPolygon);

			ImGui::Checkbox("Differential frame", &params.showFrame);

			ImGui::Checkbox("Osculating circle", &params.showOsculatingCircle);

			ImGui::Checkbox("Osculating plane", &params.showOsculatingPlane);

			ImGui::SliderFloat("Vector scale", &params.vectorScale, 0.05F, 2.0F);

			if (params.kind == CurveKind::NURBS)
			{
				ImGui::Separator();

				ImGui::TextWrapped("NURBS: positive weights control "
								   "the influence of control points.");

				for (std::size_t i = 0; i < params.weights.size(); ++i)
				{
					char label[32];

					std::snprintf(label, sizeof(label), "Weight %zu", i);

					changed |= ImGui::SliderFloat(label, &params.weights[i], 0.05F, 5.0F);
				}
			}

			rebuildSpline(params);

			try
			{
				const auto evaluator = [&](float u) { return evaluateCurve(params, u); };

				const auto sample	 = curves::sampleNumerically(evaluator, params.parameter, 0.0F, 1.0F);

				const auto frame	 = curves::differentialFrame(sample);

				ImGui::Separator();

				ImGui::Text("Speed |C'|: %.5f", frame.speed);

				ImGui::Text("Curvature kappa: %.5f", frame.curvature);

				ImGui::Text("Torsion tau: %.5f", frame.torsion);

				if (std::isfinite(frame.radiusOfCurvature))
				{
					ImGui::Text("Radius 1/kappa: %.5f", frame.radiusOfCurvature);
				}
				else
				{
					ImGui::TextUnformatted("Radius: infinity / undefined");
				}
			}
			catch (const std::exception& e)
			{
				ImGui::Text("Curve error: %s", e.what());
			}

			if (changed) rebuildSpline(params);
		});
}

Application& getApp()
{
	static auto app = di::getContext().create<Application>();

	return app;
}

}  // namespace

void init()
{
	static Parameters params;

	setupScene(params);
	setupInteractionLogic(params);
	setupUI(params);
}

void drawNextFrame()
{
	static Timepoint previous = Clock::now();

	const Timepoint now		  = Clock::now();

	const Nanoseconds dt	  = now - previous;

	previous				  = now;

	getApp().drawNextFrame(dt);
}

void startInfiniteLoop()
{
	getApp().run();
}

}  // namespace gs

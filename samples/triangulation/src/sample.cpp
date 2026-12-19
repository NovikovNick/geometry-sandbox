#include "sample.h"
#include "triangulation_math.h"

#include "config/configuration.h"
#include "core/application.h"
#include "core/camera_controller_service.h"
#include "core/scene_service.h"
#include "core/settings.h"
#include "render/graphics_device.h"
#include "ui/manager.h"

#include "imgui.h"

#include <algorithm>
#include <chrono>
#include <vector>

namespace gs
{
namespace
{

using triangulation::Edge;
using triangulation::Mesh;
using triangulation::Point;

enum class Algorithm
{
	EarClipping,
	Delaunay,
	ConstrainedDelaunay,
	AdvancingFront,
	AdaptiveTessellation
};

struct Parameters
{
	Algorithm algorithm		= Algorithm::EarClipping;

	int adaptiveDepth		= 2;
	float adaptiveThreshold = 0.75F;

	bool showPoints			= true;
	bool showBoundary		= true;
	bool showConstraints	= true;

	Mesh mesh;
};

const std::vector<Point>& polygon()
{
	static const std::vector<Point> points{{-3.0, -2.0}, {0.0, -2.5}, {3.0, -2.0}, {2.5, 1.5}, {0.0, 2.5}, {-2.5, 1.5}};

	return points;
}

const std::vector<Point>& pointCloud()
{
	static const std::vector<Point> points{{-3.0, -2.0},
										   {0.0, -2.5},
										   {3.0, -2.0},
										   {2.5, 1.5},
										   {0.0, 2.5},
										   {-2.5, 1.5},

										   {-1.5, -0.5},
										   {0.0, 0.0},
										   {1.5, -0.4},
										   {0.8, 1.0},
										   {-1.0, 1.1},
										   {0.2, -1.2}};

	return points;
}

std::vector<Edge> polygonConstraints()
{
	const int n = static_cast<int>(polygon().size());

	std::vector<Edge> edges;
	edges.reserve(n + 1);

	for (int i = 0; i < n; ++i)
		edges.emplace_back(i, (i + 1) % n);

	// Additional internal constrained segment.
	edges.emplace_back(0, 3);

	return edges;
}

void rebuildMesh(Parameters& params)
{
	switch (params.algorithm)
	{
		case Algorithm::EarClipping: params.mesh = triangulation::earClipping(polygon()); break;

		case Algorithm::Delaunay: params.mesh = triangulation::delaunay(pointCloud()); break;

		case Algorithm::ConstrainedDelaunay:
			params.mesh = triangulation::constrainedDelaunay(pointCloud(), polygonConstraints());
			break;

		case Algorithm::AdvancingFront: params.mesh = triangulation::advancingFront(polygon()); break;

		case Algorithm::AdaptiveTessellation:
			params.mesh = triangulation::adaptiveTessellation(polygon(), params.adaptiveDepth, params.adaptiveThreshold);
			break;
	}
}

Vec3 toVec3(const Point& p)
{
	return {static_cast<float>(p.x), static_cast<float>(p.y), 0.0F};
}

bool isConstraint(const Edge& edge, const Mesh& mesh)
{
	return std::find(mesh.constraints.begin(), mesh.constraints.end(), edge) != mesh.constraints.end();
}

void drawMesh(const Mesh& mesh, render::IGraphicsDevice& graphic, const Settings& settings, const Parameters& params)
{
	const float thickness = settings.lineThickness;

	// Draw triangulation edges.
	const auto edges = triangulation::triangleEdges(mesh.triangles);

	for (const auto& edge : edges)
	{
		const bool constrained = isConstraint(edge, mesh);

		if (constrained && !params.showConstraints) continue;

		graphic.drawLine(toVec3(mesh.points[edge.a]),
						 toVec3(mesh.points[edge.b]),
						 constrained ? thickness * 2.0F : thickness,
						 constrained ? Color::red() : Color::white());
	}

	// Draw polygon boundary separately.
	if (params.showBoundary)
	{
		for (const auto& edge : mesh.boundary)
		{
			graphic.drawLine(toVec3(mesh.points[edge.a]), toVec3(mesh.points[edge.b]), thickness * 1.5F, Color::cyan());
		}
	}

	if (params.showPoints)
	{
		for (const auto& point : mesh.points)
			graphic.drawPoint(toVec3(point), Color::yellow(), 0.07F);
	}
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

	camera.position		   = Vec3{0.0F, 0.0F, 10.0F};
	cameraService.lookAt(camera, Vec3{0.0F, 0.0F, 0.0F});

	camera.perspective	   = false;
	camera.fovY			   = 150.0F;

	settings.showCursorRay = false;

	cameraController.setControllerType(CameraControllerType::Orbit);

	rebuildMesh(params);

	renderer.onRender([&] { drawMesh(params.mesh, graphic, settings, params); });
}

void setupUI(Parameters& params)
{
	auto& uiManager = di::getContext().create<IUIManager&>();

	uiManager.onDetailsViewDraw(
		[&]
		{
			bool changed = false;

			{
				static const char* names[] = {"Ear Clipping",
											  "Delaunay",
											  "Constrained Delaunay",
											  "Advancing Front",
											  "Adaptive Tessellation"};

				int selected			   = static_cast<int>(params.algorithm);

				if (ImGui::Combo("Algorithm", &selected, names, 5))
				{
					params.algorithm = static_cast<Algorithm>(selected);
					changed			 = true;
				}
			}

			ImGui::Separator();

			ImGui::Checkbox("Show points", &params.showPoints);
			ImGui::Checkbox("Show boundary", &params.showBoundary);
			ImGui::Checkbox("Show constraints", &params.showConstraints);

			if (params.algorithm == Algorithm::AdaptiveTessellation)
			{
				ImGui::Separator();
				ImGui::TextUnformatted("Adaptive tessellation");

				changed |= ImGui::SliderInt("Max depth", &params.adaptiveDepth, 0, 5);

				changed |= ImGui::SliderFloat("Edge threshold", &params.adaptiveThreshold, 0.1F, 2.5F);
			}

			if (changed) rebuildMesh(params);

			ImGui::Separator();

			ImGui::Text("Vertices: %zu", params.mesh.points.size());

			ImGui::Text("Triangles: %zu", params.mesh.triangles.size());

			ImGui::Text("Edges: %zu", triangulation::triangleEdges(params.mesh.triangles).size());

			if (params.algorithm == Algorithm::AdvancingFront)
			{
				ImGui::TextWrapped("Educational advancing-front example for a convex "
								   "polygon. This is not a general-purpose mesher.");
			}

			if (params.algorithm == Algorithm::ConstrainedDelaunay)
			{
				ImGui::TextWrapped("Red edges are requested constraints. Edge recovery "
								   "is a simplified demonstration.");
			}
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
/**
 * @brief research meshes in details...
 */
#include "sample.h"
#include "brep_min.h"

#include "animation/dsl.h"
#include "animation/handle.h"
#include "animation/manager.h"
#include "animation/player_manager.h"
#include "config/configuration.h"
#include "core/application.h"
#include "core/camera_controller_service.h"
#include "core/ecs.h"
#include "core/input_manager.h"
#include "core/job_manager.h"
#include "core/math.h"
#include "core/resource_manager.h"
#include "core/scene_service.h"
#include "core/types.h"
#include "feature/camera_idle_rotation_manager.h"
#include "interaction/ecs_components.h"
#include "interaction/service.h"
#include "render/graphics_device.h"
#include "ui/manager.h"
#include "ui/state_manager.h"
#include "ui/ui.h"

#include "raylib.h"
#include "raymath.h"

#include <algorithm>
#include <cassert>
#include <chrono>
#include <filesystem>

namespace gs
{
namespace
{

void generateSmoothNormals(const std::vector<Vec3>& vertices, const std::vector<unsigned short>& indices, std::vector<Vec3>& normals)
{
	if (indices.size() % 3 != 0) throw std::runtime_error("Invalid triangle indices");

	normals.assign(vertices.size(), Vec3::Zero());

	// Accumulate face normals into vertex normals
	for (size_t i = 0; i < indices.size(); i += 3)
	{
		int ia = indices[i];
		int ib = indices[i + 1];
		int ic = indices[i + 2];

		// assert(ia >= vertices.size() || ib >= vertices.size() || ic >= vertices.size());

		Vec3 a = vertices[ia];
		Vec3 b = vertices[ib];
		Vec3 c = vertices[ic];

		// Not normalized: area-weighted normals
		Vec3 faceNormal = (b - a).cross(c - a);

		normals[ia]		= normals[ia] + faceNormal;
		normals[ib]		= normals[ib] + faceNormal;
		normals[ic]		= normals[ic] + faceNormal;
	}

	for (Vec3& normal : normals)
	{
		normal.normalize();
	}
}

Mesh GenerateRaylibMesh(const IndexedGeometry& geometry)
{
	if (geometry.vertices.empty() || geometry.indices.empty()) throw std::runtime_error("Empty geometry");

	if (geometry.indices.size() % 3 != 0) throw std::runtime_error("Invalid index count");

	if (geometry.vertices.size() > 65535) throw std::runtime_error("Too many vertices for 16-bit indices");

	std::vector<Vec3> normals;

	generateSmoothNormals(geometry.vertices, geometry.indices, normals);

	Mesh mesh		   = {0};

	mesh.vertexCount   = (int)geometry.vertices.size();
	mesh.triangleCount = (int)(geometry.indices.size() / 3);

	// Allocate vertex positions
	mesh.vertices = (float*)MemAlloc(mesh.vertexCount * 3 * sizeof(float));

	// Allocate vertex normals
	mesh.normals = (float*)MemAlloc(mesh.vertexCount * 3 * sizeof(float));

	// Allocate indices
	mesh.indices = (unsigned short*)MemAlloc(geometry.indices.size() * sizeof(unsigned short));

	if (!mesh.vertices || !mesh.normals || !mesh.indices) throw std::runtime_error("Mesh allocation failed");

	// Copy positions and normals
	for (int i = 0; i < mesh.vertexCount; i++)
	{
		const Vec3& p			 = geometry.vertices[i];
		const Vec3& n			 = normals[i];

		mesh.vertices[i * 3 + 0] = p.x();
		mesh.vertices[i * 3 + 1] = p.y();
		mesh.vertices[i * 3 + 2] = p.z();

		mesh.normals[i * 3 + 0]	 = n.x();
		mesh.normals[i * 3 + 1]	 = n.y();
		mesh.normals[i * 3 + 2]	 = n.z();
	}

	std::memcpy(mesh.indices, geometry.indices.data(), geometry.indices.size() * sizeof(unsigned short));

	// Upload to GPU
	UploadMesh(&mesh, false);

	return mesh;
}

/** @brief Parameters that the user configures through the UI update or dragging scene objects */
struct Parameters
{
	IndexedGeometry geometry;
	brep::BrepStorage brep;
	Model model;
	bool loaded = false;
};

brep::BrepStorage createCube()
{

	using namespace gs::brep;

	BrepBuilder builder;

	// Geometry: Points
	Index p0 = builder.addPoint({0, 0, 0});
	Index p1 = builder.addPoint({1, 0, 0});
	Index p2 = builder.addPoint({1, 1, 0});
	Index p3 = builder.addPoint({0, 1, 0});

	Index p4 = builder.addPoint({0, 0, 1});
	Index p5 = builder.addPoint({1, 0, 1});
	Index p6 = builder.addPoint({1, 1, 1});
	Index p7 = builder.addPoint({0, 1, 1});

	// Geometry: Lines
	Index c0  = builder.addLine({0, 0, 0}, {1, 0, 0});
	Index c1  = builder.addLine({1, 0, 0}, {1, 1, 0});
	Index c2  = builder.addLine({1, 1, 0}, {0, 1, 0});
	Index c3  = builder.addLine({0, 1, 0}, {0, 0, 0});

	Index c4  = builder.addLine({0, 0, 1}, {1, 0, 1});
	Index c5  = builder.addLine({1, 0, 1}, {1, 1, 1});
	Index c6  = builder.addLine({1, 1, 1}, {0, 1, 1});
	Index c7  = builder.addLine({0, 1, 1}, {0, 0, 1});

	Index c8  = builder.addLine({0, 0, 0}, {0, 0, 1});
	Index c9  = builder.addLine({1, 0, 0}, {1, 0, 1});
	Index c10 = builder.addLine({1, 1, 0}, {1, 1, 1});
	Index c11 = builder.addLine({0, 1, 0}, {0, 1, 1});

	// Geometry: Planes
	Index sBottom = builder.addPlane({0, 0, 0}, {0, 0, -1});
	Index sTop	  = builder.addPlane({0, 0, 1}, {0, 0, 1});
	Index sFront  = builder.addPlane({0, 0, 0}, {0, -1, 0});
	Index sBack	  = builder.addPlane({0, 1, 0}, {0, 1, 0});
	Index sLeft	  = builder.addPlane({0, 0, 0}, {-1, 0, 0});
	Index sRight  = builder.addPlane({1, 0, 0}, {1, 0, 0});

	// Topology: Vertices
	Index v0 = builder.addVertex(p0);
	Index v1 = builder.addVertex(p1);
	Index v2 = builder.addVertex(p2);
	Index v3 = builder.addVertex(p3);

	Index v4 = builder.addVertex(p4);
	Index v5 = builder.addVertex(p5);
	Index v6 = builder.addVertex(p6);
	Index v7 = builder.addVertex(p7);

	// Topology: Edges
	Index e0  = builder.addEdge(v0, v1, c0);
	Index e1  = builder.addEdge(v1, v2, c1);
	Index e2  = builder.addEdge(v2, v3, c2);
	Index e3  = builder.addEdge(v3, v0, c3);

	Index e4  = builder.addEdge(v4, v5, c4);
	Index e5  = builder.addEdge(v5, v6, c5);
	Index e6  = builder.addEdge(v6, v7, c6);
	Index e7  = builder.addEdge(v7, v4, c7);

	Index e8  = builder.addEdge(v0, v4, c8);
	Index e9  = builder.addEdge(v1, v5, c9);
	Index e10 = builder.addEdge(v2, v6, c10);
	Index e11 = builder.addEdge(v3, v7, c11);

	// Helper: Create Wire
	auto createWire = [&](std::initializer_list<Index> edges)
	{
		Index wire = builder.addWire();

		for (Index edge : edges)
			builder.addEdgeToWire(wire, edge);

		return wire;
	};

	// Bottom
	Index wBottom = createWire({e0, e1, e2, e3});

	// Top
	Index wTop = createWire({e4, e5, e6, e7});

	// Front
	Index wFront = createWire({e0, e9, e4, e8});

	// Back
	Index wBack = createWire({e2, e10, e6, e11});

	// Left
	Index wLeft = createWire({e3, e8, e7, e11});

	// Right
	Index wRight = createWire({e1, e10, e5, e9});

	// Faces
	Index fBottom = builder.addFace(sBottom);
	Index fTop	  = builder.addFace(sTop);
	Index fFront  = builder.addFace(sFront);
	Index fBack	  = builder.addFace(sBack);
	Index fLeft	  = builder.addFace(sLeft);
	Index fRight  = builder.addFace(sRight);

	builder.addWireToFace(fBottom, wBottom);
	builder.addWireToFace(fTop, wTop);
	builder.addWireToFace(fFront, wFront);
	builder.addWireToFace(fBack, wBack);
	builder.addWireToFace(fLeft, wLeft);
	builder.addWireToFace(fRight, wRight);

	// Finalize
	return builder.build();
}

/** @brief Create scene objecs and define colors, radiuses, font sizes and etc */
void setupScene(Parameters& params)
{
	// NOLINTBEGIN(*-magic-numbers)
	auto& ctx					  = di::getContext();
	auto& app					  = ctx.create<Application&>();	 // Application should be created first
	auto& uiStateManager		  = ctx.create<IUIStateManager&>();
	auto& sceneService			  = ctx.create<ISceneService&>();
	auto& renderer				  = ctx.create<render::ISceneRenderer&>();
	auto& resources				  = ctx.create<IResourceManager&>();
	auto& graphic				  = ctx.create<render::IGraphicsDevice&>();
	auto& cameraService			  = ctx.create<ICameraService&>();
	auto& cameraControllerService = ctx.create<ICameraControllerService&>();
	auto& input					  = ctx.create<IInputManager&>();
	auto& jobs					  = ctx.create<IJobManager&>();
	auto& log					  = ctx.create<ILogManager&>();
	auto& settings				  = ctx.create<Settings&>();

	// camera
	Camera& camera	= uiStateManager.getState().getActiveCamera();
	camera.position = Vec3{7, 7, 7};
	cameraService.lookAt(camera, Vec3{0, 1, 0});

	{  // brep

		// Finalize
		params.brep = createCube();

		// Triangulation
		params.geometry = toIndexedGeometry(params.brep);
	}

	Mesh mesh	 = GenerateRaylibMesh(params.geometry);
	params.model = LoadModelFromMesh(mesh);

	resources.loadShaderAsync({.vertex = "shaders/glsl330/normals.vs", .fragment = "shaders/glsl330/normals.fs"},
							  [&](Shader& shader)
							  {
								  int baseColorLoc = GetShaderLocation(shader, "baseColor");

								  float color[]	   = {0.2F, 0.65F, 0.9F, 1.0F};

								  SetShaderValue(shader, baseColorLoc, color, SHADER_UNIFORM_VEC4);

								  params.model.materials[0].shader = shader;
								  params.loaded					   = true;
							  });

	// render
	renderer.onRender(
		[&]
		{
			if (params.loaded)
			{
				for (const brep::Face& face : params.brep.faces())
				{
					const brep::Plane& plane	= params.brep.planes()[face.surface];
					const Vec3 normal			= plane.normal.normalized();
					Vec3 faceCenter				= Vec3::Zero();
					brep::Index facePointCount	= 0;

					const brep::Index faceIndex = static_cast<brep::Index>(&face - params.brep.faces().data());
					for (brep::Index wire : params.brep.faceWires(faceIndex))
					{
						for (const brep::OrientedEdge& edge : params.brep.wireEdges(wire))
						{
							const brep::Edge& brepEdge = params.brep.edge(edge.index());
							faceCenter += params.brep.points()[params.brep.vertex(brepEdge.vertex0).point].position;
							faceCenter += params.brep.points()[params.brep.vertex(brepEdge.vertex1).point].position;
							facePointCount += 2;
						}
					}

					if (facePointCount > 0) faceCenter /= static_cast<float>(facePointCount);

					graphic.drawArrow(faceCenter,
									  faceCenter + normal * 0.35F,
									  settings.lineThickness,
									  Color::yellow(),
									  settings.gizmoArrowSize);

					for (brep::Index wire : params.brep.faceWires(faceIndex))
					{
						for (const brep::OrientedEdge& edge : params.brep.wireEdges(wire))
						{
							const brep::Edge& e		  = params.brep.edge(edge.index());

							const brep::Point& point0 = params.brep.points()[params.brep.vertex(e.vertex0).point];
							const brep::Point& point1 = params.brep.points()[params.brep.vertex(e.vertex1).point];

							const Vec3& start		  = edge.reversed() ? point1.position : point0.position;
							const Vec3& end			  = edge.reversed() ? point0.position : point1.position;

							graphic.drawArrow(start, end, settings.lineThickness, Color::cyan(), settings.gizmoArrowSize);
						}
					}
				}

				log.frameLog("params.model.meshCount {}", params.model.meshCount);
				DrawModel(params.model, Vector3{0, 0, 0}, 1.0F, ::GREEN);
			}
		});

	// NOLINTEND(*-magic-numbers)
}

void setupPlaybackAnimation() {}

void updateScene(const Parameters& params) {}

void setupInteractionLogic(Parameters& params) {}

void setupUI(Parameters& params) {}

Application& getApp()
{
	static auto instance = di::getContext().create<Application>();
	return instance;
}
}  // namespace

void init()
{
	static Parameters params;

	setupScene(params);
	setupInteractionLogic(params);
	setupUI(params);
	setupPlaybackAnimation();

	updateScene(params);
}

void drawNextFrame()
{
	static Timepoint prev		= Clock::now();
	const Timepoint now			= Clock::now();
	const Nanoseconds timeDelta = now - prev;
	prev						= now;

	getApp().drawNextFrame(timeDelta);
}

void startInfiniteLoop()
{
	getApp().run();
}

}  // namespace gs

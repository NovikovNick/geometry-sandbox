
#include "sample.h"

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

// Open CASCADE
#include <BRepMesh_IncrementalMesh.hxx>
#include <BRep_Tool.hxx>
#include <IFSelect_ReturnStatus.hxx>
#include <Poly_Triangulation.hxx>
#include <STEPControl_Reader.hxx>
#include <TopAbs_Orientation.hxx>
#include <TopAbs_ShapeEnum.hxx>
#include <TopExp_Explorer.hxx>
#include <TopLoc_Location.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Face.hxx>
#include <TopoDS_Shape.hxx>

#include "raylib.h"
#include "raymath.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

namespace gs
{
namespace
{

struct Triangle
{
	std::array<Vec3, 3> vertices;
};

struct MeshGeometry
{
	std::vector<Triangle> triangles;
	Vec3 center = Vec3::Zero();
	float scale = 1.0F;
};

struct Parameters
{
	TopoDS_Shape shape{};
	MeshGeometry geometry{};
	Mesh mesh{};
	Model model{};
	bool loaded = false;
};

TopoDS_Shape loadStep(ILogManager& log, const std::filesystem::path& relativePath)
{
	std::filesystem::path path = std::filesystem::current_path() / "resources" / relativePath;

	STEPControl_Reader reader;
	const IFSelect_ReturnStatus status = reader.ReadFile(path.string().c_str());
	if (status != IFSelect_RetDone)
	{
		log.log("status != IFSelect_RetDone for {}", path.string());
		throw std::runtime_error("Open CASCADE failed to read STEP file: " + path.string());
	}

	if (reader.TransferRoots() == 0)
	{
		log.log("reader.TransferRoots() == 0 for {}", path.string());
		throw std::runtime_error("STEP file contains no transferable geometry: " + path.string());
	}

	TopoDS_Shape shape = reader.OneShape();

	if (shape.IsNull())
	{
		log.log("shape.IsNull() for {}", path.string());
		throw std::runtime_error("STEP reader returned an empty shape");
	}

	log.log("Loaded {}", path.string());
	return shape;
}

MeshGeometry triangulateShape(const TopoDS_Shape& shape)
{
	constexpr double linearDeflection  = 0.1;
	constexpr double angularDeflection = 0.35;

	BRepMesh_IncrementalMesh mesher(shape, linearDeflection, Standard_False, angularDeflection, Standard_True);

	if (!mesher.IsDone())
	{
		throw std::runtime_error("Open CASCADE tessellation failed");
	}

	MeshGeometry result;

	Vec3 min = Vec3::Constant(std::numeric_limits<float>::max());

	Vec3 max = Vec3::Constant(std::numeric_limits<float>::lowest());

	for (TopExp_Explorer explorer(shape, TopAbs_FACE); explorer.More(); explorer.Next())
	{
		const TopoDS_Face face = TopoDS::Face(explorer.Current());

		TopLoc_Location location;

		Handle(Poly_Triangulation) triangulation = BRep_Tool::Triangulation(face, location);

		if (triangulation.IsNull()) continue;

		const gp_Trsf transform = location.Transformation();

		const bool reversed		= face.Orientation() == TopAbs_REVERSED;

		for (Standard_Integer i = 1; i <= triangulation->NbTriangles(); ++i)
		{
			Standard_Integer a, b, c;

			triangulation->Triangle(i).Get(a, b, c);

			if (reversed) std::swap(b, c);

			const std::array<Standard_Integer, 3> indices = {a, b, c};

			Triangle triangle;

			for (std::size_t j = 0; j < 3; ++j)
			{
				const gp_Pnt point = triangulation->Node(indices[j]).Transformed(transform);

				const Vec3 vertex{static_cast<float>(point.X()), static_cast<float>(point.Y()), static_cast<float>(point.Z())};

				triangle.vertices[j] = vertex;

				min					 = min.cwiseMin(vertex);
				max					 = max.cwiseMax(vertex);
			}

			result.triangles.push_back(triangle);
		}
	}

	if (result.triangles.empty())
	{
		throw std::runtime_error("STEP model contains no triangulated faces");
	}

	result.center			 = (min + max) * 0.5F;

	const float maxDimension = (max - min).maxCoeff();

	if (maxDimension <= 0.0F)
	{
		throw std::runtime_error("STEP model has invalid dimensions");
	}

	// Normalize model dimensions for convenient camera positioning.
	result.scale = 2.0F / maxDimension;

	return result;
}

Mesh generateRaylibMesh(const MeshGeometry& geometry)
{
	constexpr std::size_t maxVertices = std::numeric_limits<unsigned short>::max();

	const std::size_t vertexCount	  = geometry.triangles.size() * 3;

	if (vertexCount == 0 || vertexCount > maxVertices)
	{
		throw std::length_error("Raylib mesh exceeds the 16-bit index limit");
	}

	Mesh mesh{};

	mesh.vertexCount   = static_cast<int>(vertexCount);

	mesh.triangleCount = static_cast<int>(geometry.triangles.size());

	mesh.vertices	   = static_cast<float*>(MemAlloc(vertexCount * 3 * sizeof(float)));

	mesh.normals	   = static_cast<float*>(MemAlloc(vertexCount * 3 * sizeof(float)));

	mesh.indices	   = static_cast<unsigned short*>(MemAlloc(vertexCount * sizeof(unsigned short)));

	if (!mesh.vertices || !mesh.normals || !mesh.indices)
	{
		UnloadMesh(mesh);

		throw std::runtime_error("Failed to allocate raylib mesh");
	}

	std::size_t vertexIndex = 0;

	for (const Triangle& triangle : geometry.triangles)
	{
		std::array<Vec3, 3> vertices;

		for (std::size_t i = 0; i < 3; ++i)
		{
			vertices[i] = (triangle.vertices[i] - geometry.center) * geometry.scale;
		}

		Vec3 normal		   = (vertices[1] - vertices[0]).cross(vertices[2] - vertices[0]);

		const float length = normal.norm();

		if (length <= 1e-10F) continue;

		normal /= length;

		for (const Vec3& vertex : vertices)
		{
			const std::size_t offset  = vertexIndex * 3;

			mesh.vertices[offset + 0] = vertex.x();
			mesh.vertices[offset + 1] = vertex.y();
			mesh.vertices[offset + 2] = vertex.z();

			mesh.normals[offset + 0]  = normal.x();
			mesh.normals[offset + 1]  = normal.y();
			mesh.normals[offset + 2]  = normal.z();

			mesh.indices[vertexIndex] = static_cast<unsigned short>(vertexIndex);

			++vertexIndex;
		}
	}

	if (vertexIndex != vertexCount)
	{
		mesh.vertexCount   = static_cast<int>(vertexIndex);
		mesh.triangleCount = static_cast<int>(vertexIndex / 3);
	}

	if (mesh.triangleCount == 0)
	{
		UnloadMesh(mesh);

		throw std::runtime_error("STEP model has no valid triangles");
	}

	UploadMesh(&mesh, false);

	return mesh;
}

/**
 * @brief Create scene and load STEP model.
 */
void setupScene(Parameters& params)
{
	// NOLINTBEGIN(*-magic-numbers)

	auto& ctx					  = di::getContext();

	auto& app					  = ctx.create<Application&>();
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

	// Camera
	Camera& camera	= uiStateManager.getState().getActiveCamera();

	camera.position = Vec3{3.5F, 3.0F, 3.5F};

	cameraService.lookAt(camera, Vec3::Zero());

	jobs.schedule(
		[&]()
		{
			// STEP import and tessellation.
			// const TopoDS_Shape shape = loadStep("models/block.stp");
			params.shape	= loadStep(log, "models/boeing_part.stp");
			params.geometry = triangulateShape(params.shape);
			log.log("STEP triangulation: {} triangles", params.geometry.triangles.size());

			// Generate GPU mesh.
			params.mesh	 = generateRaylibMesh(params.geometry);

			params.model = LoadModelFromMesh(params.mesh);

			// Configure material shader.
			resources.loadShaderAsync({.vertex = "shaders/glsl330/normals.vs", .fragment = "shaders/glsl330/normals.fs"},
									  [&](Shader& shader)
									  {
										  const int baseColorLoc = GetShaderLocation(shader, "baseColor");

										  const float color[]	 = {0.2F, 0.65F, 0.9F, 1.0F};

										  SetShaderValue(shader, baseColorLoc, color, SHADER_UNIFORM_VEC4);

										  for (int i = 0; i < params.model.materialCount; ++i)
										  {
											  params.model.materials[i].shader = shader;
										  }

										  params.loaded = true;
										  log.log("Load model's shader ");
									  });
		});

	// Rendering.
	renderer.onRender(
		[&]
		{
			if (params.loaded)
			{
				DrawModel(params.model, Vector3{0.0F, 0.0F, 0.0F}, 1.0F, ::WHITE);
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

/** @brief
 * Boundary Representation
 * Object storage: SoA or compact AoS
 * Connections: 32-bit indices
 * Geometry: Separate arrays
 * Face contours: CSR
 * Memory allocation: Single construction stage
 * Reading: Immutable
 * Polymorphism: Outside the hot loop
 * Edge orientation: Least significant bit of the index
 */
#ifndef BREP_SAMPLE_TYPES_H
#define BREP_SAMPLE_TYPES_H

#include "core/math.h"
#include "core/types.h"

#include <cstdint>
#include <limits>
#include <type_traits>

namespace gs::brep
{

using Index							 = std::uint32_t;
inline constexpr Index kInvalidIndex = std::numeric_limits<Index>::max();
inline constexpr Index kMaxIndex	 = kInvalidIndex - 1;

// Geometry

/**
 * @brief Surface geometry descriptor.
 *
 * Geometry-specific implementations are stored outside
 * the topology arrays.
 */
struct Surface
{
	Index type = kInvalidIndex;
	Index data = kInvalidIndex;
};

/**
 * @brief Curve geometry descriptor.
 */
struct Curve
{
	Index type = kInvalidIndex;
	Index data = kInvalidIndex;
};

// Topology

/**
 * @brief Geometric vertex.
 *
 * References a point in the external geometry array.
 */
struct Vertex
{
	Index point = kInvalidIndex;
};

/**
 * @brief Topological edge.
 *
 * The low bit of each oriented reference represents
 * edge orientation:
 *
 *   ref & ~1u - edge index
 *   ref &  1u - orientation
 *
 * An edge connects two vertices.
 */
struct Edge
{
	Index vertex0 = kInvalidIndex;
	Index vertex1 = kInvalidIndex;
	Index curve	  = kInvalidIndex;
};

struct Wire
{
	Index edgeOffset = 0;
	Index edgeCount	 = 0;
};

/**
 * @brief Topological face.
 *
 * Its boundary is represented by a CSR range:
 *
 *   loopOffset - first oriented edge reference
 *   loopCount  - number of references
 *
 * Surface references the external surface geometry array.
 */
struct Face
{
	Index surface	 = kInvalidIndex;
	Index wireOffset = 0;
	Index wireCount	 = 0;
};

/**
 * @brief Closed boundary shell.
 *
 * Faces are stored as a contiguous CSR range.
 */
struct Shell
{
	Index faceOffset = 0;
	Index faceCount	 = 0;
};

// Oriented references

/**
 * @brief Encodes edge index and orientation in 32 bits.
 *
 * Bit 0: orientation
 * Bits 1-31: edge index
 */
struct OrientedEdge
{
	Index value						  = kInvalidIndex;

	constexpr OrientedEdge() noexcept = default;

	constexpr OrientedEdge(Index edgeIndex, bool reversed) noexcept : value((edgeIndex << 1u) | static_cast<Index>(reversed)) {}

	[[nodiscard]] constexpr Index index() const noexcept { return value >> 1u; }

	[[nodiscard]] constexpr bool reversed() const noexcept { return (value & 1u) != 0; }

	[[nodiscard]] constexpr bool valid() const noexcept { return value != kInvalidIndex; }

	[[nodiscard]] static constexpr OrientedEdge invalid() noexcept { return {}; }
};

// CSR ranges

/** @brief Generic compressed sparse row range. */
struct CsrRange
{
	Index offset = 0;
	Index count	 = 0;

	[[nodiscard]] constexpr Index end() const noexcept { return offset + count; }

	[[nodiscard]] constexpr bool empty() const noexcept { return count == 0; }
};

// Geometry type identifiers

enum class SurfaceType : uint8_t
{
	Plane,
	Cylinder,
	Cone,
	Sphere,
	Torus,
	Nurbs
};

enum class CurveType : uint8_t
{
	Line,
	Circle,
	Ellipse,
	Hyperbola,
	Parabola,
	Nurbs
};

// Surface primitives

struct Plane
{
	Vec3 origin;
	Vec3 normal;
};

struct Cylinder
{
	Vec3 origin;
	Vec3 axis;
	double radius;
};

struct Cone
{
	Vec3 apex;
	Vec3 axis;
	double halfAngle;
};

struct Sphere
{
	Vec3 center;
	double radius;
};

struct Torus
{
	Vec3 center;
	Vec3 axis;
	double majorRadius;
	double minorRadius;
};

// NURBS surface descriptor.
// Variable-size data is stored in external pools.

struct NurbsSurface
{
	Index controlPointOffset;
	Index weightOffset;
	Index knotUOffset;
	Index knotVOffset;

	Index countU;
	Index countV;

	Index knotUCount;
	Index knotVCount;

	uint8_t degreeU;
	uint8_t degreeV;
};

// Curve primitives

struct Line
{
	Vec3 origin;
	Vec3 direction;
};

struct Circle
{
	Vec3 center;
	Vec3 normal;
	double radius;
};

struct Ellipse
{
	Vec3 center;
	Vec3 axisU;
	Vec3 axisV;
	double radiusU;
	double radiusV;
};

struct Hyperbola
{
	Vec3 center;
	Vec3 axisU;
	Vec3 axisV;
	double majorRadius;
	double minorRadius;
};

struct Parabola
{
	Vec3 vertex;
	Vec3 axis;
	Vec3 transverse;
	double focalLength;
};

struct NurbsCurve
{
	Index controlPointOffset;
	Index weightOffset;
	Index knotOffset;

	Index controlPointCount;
	Index knotCount;

	uint8_t degree;
};

class BrepStorage
{
	// Surfaces
	std::vector<Plane> planes_;
	std::vector<Cylinder> cylinders_;
	std::vector<Cone> cones_;
	std::vector<Sphere> spheres_;
	std::vector<Torus> tori_;
	std::vector<NurbsSurface> nurbsSurfaces_;

	// Curves
	std::vector<Line> lines_;
	std::vector<Circle> circles_;
	std::vector<Ellipse> ellipses_;
	std::vector<Hyperbola> hyperbolas_;
	std::vector<Parabola> parabolas_;
	std::vector<NurbsCurve> nurbsCurves_;

	// NURBS shared pools
	std::vector<Vec3> controlPoints_;
	std::vector<double> weights_;
	std::vector<double> knots_;

	// Topology
	std::vector<Vertex> vertices_;
	std::vector<Edge> edges_;
	std::vector<Face> faces_;
	std::vector<Loop> loops_;
	std::vector<Shell> shells_;

	// CSR
	std::vector<OrientedEdge> faceEdges_;
	std::vector<Index> shellFaces_;
};

// Layout guarantees

static_assert(sizeof(Index) == 4);
static_assert(sizeof(OrientedEdge) == 4);

static_assert(std::is_trivially_copyable_v<Vertex>);
static_assert(std::is_trivially_copyable_v<Edge>);
static_assert(std::is_trivially_copyable_v<Face>);
static_assert(std::is_trivially_copyable_v<Shell>);
static_assert(std::is_trivially_copyable_v<Surface>);
static_assert(std::is_trivially_copyable_v<Curve>);

}  // namespace gs::brep

#endif	// BREP_SAMPLE_TYPES_H

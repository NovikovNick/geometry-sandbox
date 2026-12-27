/** @brief Boundary Representation
 *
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

#include <cassert>
#include <cstdint>
#include <limits>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace gs::brep
{

using Index							 = uint32_t;

inline constexpr Index kInvalidIndex = std::numeric_limits<Index>::max();
inline constexpr Index kMaxIndex	 = (1u << 31u) - 2u;

// Geometry

struct Point
{
	Vec3 position;
};

enum class CurveType : uint8_t
{
	Line
};

struct Line
{
	Vec3 origin;
	Vec3 direction;
};

enum class SurfaceType : uint8_t
{
	Plane
};

struct Plane
{
	Vec3 origin;
	Vec3 normal;
};

// Topology

struct Vertex
{
	Index point = kInvalidIndex;
};

struct Edge
{
	Index vertex0		= kInvalidIndex;
	Index vertex1		= kInvalidIndex;
	Index curve			= kInvalidIndex;
	CurveType curveType = CurveType::Line;
};

struct OrientedEdge
{
	Index value				= kInvalidIndex;

	OrientedEdge() noexcept = default;

	OrientedEdge(Index edgeIdx, bool reversed) noexcept
	{
		assert(edgeIdx <= kMaxIndex);
		value = (edgeIdx << 1u) | static_cast<Index>(reversed);
	}

	Index index() const noexcept { return value >> 1u; }
	bool reversed() const noexcept { return (value & 1u) != 0; }
	bool valid() const noexcept { return value != kInvalidIndex; }
};

struct Wire
{
	bool inner = false;
};

struct Face
{
	Index surface			= kInvalidIndex;
	SurfaceType surfaceType = SurfaceType::Plane;
};

// Immutable storage

class BrepBuilder;

class BrepStorage
{
	friend class BrepBuilder;

	// Geometry
	std::vector<Point> points_;
	std::vector<Line> lines_;
	std::vector<Plane> planes_;

	// Topology
	std::vector<Vertex> vertices_;
	std::vector<Edge> edges_;
	std::vector<Wire> wires_;
	std::vector<Face> faces_;

	// CSR: Face -> Wire
	std::vector<Index> faceWireOffsets_;
	std::vector<Index> faceWires_;

	// CSR: Wire -> OrientedEdge
	std::vector<Index> wireEdgeOffsets_;
	std::vector<OrientedEdge> wireEdges_;

  public:
	BrepStorage() = default;

	std::span<const Point> points() const noexcept { return points_; }
	std::span<const Line> lines() const noexcept { return lines_; }
	std::span<const Plane> planes() const noexcept { return planes_; }

	std::span<const Vertex> vertices() const noexcept { return vertices_; }
	std::span<const Edge> edges() const noexcept { return edges_; }
	std::span<const Wire> wires() const noexcept { return wires_; }
	std::span<const Face> faces() const noexcept { return faces_; }

	std::span<const Index> faceWires(Index faceIdx) const
	{
		assert(faceIdx < faces_.size());

		const Index begin = faceWireOffsets_[faceIdx];
		const Index end	  = faceWireOffsets_[faceIdx + 1];

		return {faceWires_.data() + begin, end - begin};
	}

	std::span<const OrientedEdge> wireEdges(Index wireIdx) const
	{
		assert(wireIdx < wires_.size());

		const Index begin = wireEdgeOffsets_[wireIdx];
		const Index end	  = wireEdgeOffsets_[wireIdx + 1];

		return {wireEdges_.data() + begin, end - begin};
	}

	const Face& face(Index idx) const { return faces_.at(idx); }
	const Edge& edge(Index idx) const { return edges_.at(idx); }
	const Vertex& vertex(Index idx) const { return vertices_.at(idx); }
};

// Builder

class BrepBuilder
{
	struct WireData
	{
		Wire wire;
		std::vector<OrientedEdge> edges;
	};

	struct FaceData
	{
		Face face;
		std::vector<Index> wires;
	};

	// Geometry
	std::vector<Point> points_;
	std::vector<Line> lines_;
	std::vector<Plane> planes_;

	// Topology
	std::vector<Vertex> vertices_;
	std::vector<Edge> edges_;
	std::vector<WireData> wires_;
	std::vector<FaceData> faces_;

	static Index checkedIndex(size_t size)
	{
		if (size > kMaxIndex) throw std::length_error("BRep index limit exceeded");

		return static_cast<Index>(size);
	}

  public:
	// Geometry

	Index addPoint(const Vec3& position)
	{
		const Index idx = checkedIndex(points_.size());
		points_.push_back({position});
		return idx;
	}

	Index addLine(const Vec3& origin, const Vec3& direction)
	{
		const Index idx = checkedIndex(lines_.size());
		lines_.push_back({origin, direction});
		return idx;
	}

	Index addPlane(const Vec3& origin, const Vec3& normal)
	{
		const Index idx = checkedIndex(planes_.size());
		planes_.push_back({origin, normal});
		return idx;
	}

	// Topology

	Index addVertex(Index point)
	{
		if (point >= points_.size()) throw std::out_of_range("Invalid point index");

		const Index idx = checkedIndex(vertices_.size());
		vertices_.push_back({point});
		return idx;
	}

	Index addEdge(Index vertex0, Index vertex1, Index curve)
	{
		if (vertex0 >= vertices_.size() || vertex1 >= vertices_.size()) throw std::out_of_range("Invalid vertex index");

		if (curve >= lines_.size()) throw std::out_of_range("Invalid curve index");

		const Index idx = checkedIndex(edges_.size());

		edges_.push_back({vertex0, vertex1, curve, CurveType::Line});

		return idx;
	}

	Index addWire(bool inner = false)
	{
		const Index idx = checkedIndex(wires_.size());
		wires_.push_back({Wire{inner}, {}});
		return idx;
	}

	void addEdgeToWire(Index wire, Index edge, bool reversed = false)
	{
		if (wire >= wires_.size() || edge >= edges_.size()) throw std::out_of_range("Invalid wire or edge index");

		wires_[wire].edges.emplace_back(edge, reversed);
	}

	Index addFace(Index surface)
	{
		if (surface >= planes_.size()) throw std::out_of_range("Invalid surface index");

		const Index idx = checkedIndex(faces_.size());

		faces_.push_back({Face{surface, SurfaceType::Plane}, {}});

		return idx;
	}

	void addWireToFace(Index face, Index wire)
	{
		if (face >= faces_.size() || wire >= wires_.size()) throw std::out_of_range("Invalid face or wire index");

		faces_[face].wires.push_back(wire);
	}

	// Finalization

	BrepStorage build()
	{
		BrepStorage result;

		// Transfer geometry
		result.points_ = std::move(points_);
		result.lines_  = std::move(lines_);
		result.planes_ = std::move(planes_);

		// Transfer topology
		result.vertices_ = std::move(vertices_);
		result.edges_	 = std::move(edges_);

		result.faces_.reserve(faces_.size());
		result.wires_.reserve(wires_.size());

		// Face -> Wire CSR
		result.faceWireOffsets_.reserve(faces_.size() + 1);
		result.faceWireOffsets_.push_back(0);

		for (const FaceData& face : faces_)
		{
			result.faces_.push_back(face.face);

			result.faceWires_.insert(result.faceWires_.end(), face.wires.begin(), face.wires.end());

			result.faceWireOffsets_.push_back(checkedIndex(result.faceWires_.size()));
		}

		// Wire -> OrientedEdge CSR
		result.wireEdgeOffsets_.reserve(wires_.size() + 1);
		result.wireEdgeOffsets_.push_back(0);

		for (const WireData& wire : wires_)
		{
			result.wires_.push_back(wire.wire);

			result.wireEdges_.insert(result.wireEdges_.end(), wire.edges.begin(), wire.edges.end());

			result.wireEdgeOffsets_.push_back(checkedIndex(result.wireEdges_.size()));
		}

		return result;
	}
};

}  // namespace gs::brep

namespace gs
{
struct IndexedGeometry
{
	std::vector<Vec3> vertices;
	std::vector<unsigned short> indices;
};

namespace
{

using Point2 = Eigen::Vector2d;
using Point3 = Eigen::Vector3d;

struct Triangle
{
	uint32_t a, b, c;
};

struct Segment
{
	uint32_t a, b;
};

constexpr double kEpsilon = 1e-10;

double orient2d(const Point2& a, const Point2& b, const Point2& c)
{
	const Point2 ab = b - a;
	const Point2 ac = c - a;
	return ab.x() * ac.y() - ab.y() * ac.x();
}

bool circumcircleContains(const Point2& a, const Point2& b, const Point2& c, const Point2& p)
{
	const double ax	 = a.x() - p.x();
	const double ay	 = a.y() - p.y();
	const double bx	 = b.x() - p.x();
	const double by	 = b.y() - p.y();
	const double cx	 = c.x() - p.x();
	const double cy	 = c.y() - p.y();

	const double det = (ax * ax + ay * ay) * (bx * cy - cx * by) - (bx * bx + by * by) * (ax * cy - cx * ay) +
					   (cx * cx + cy * cy) * (ax * by - bx * ay);

	return orient2d(a, b, c) > 0.0 ? det > kEpsilon : det < -kEpsilon;
}

Triangle makeTriangle(uint32_t a, uint32_t b, uint32_t c, const std::vector<Point2>& points)
{
	if (orient2d(points[a], points[b], points[c]) < 0.0) std::swap(b, c);

	return {a, b, c};
}

// Bowyer-Watson Delaunay triangulation.
std::vector<Triangle> delaunay(const std::vector<Point2>& input)
{
	if (input.size() < 3) return {};

	std::vector<Point2> points = input;

	Point2 min				   = points[0];
	Point2 max				   = points[0];

	for (const Point2& p : points)
	{
		min = min.cwiseMin(p);
		max = max.cwiseMax(p);
	}

	const Point2 center = (min + max) * 0.5;
	const double radius = std::max((max - min).norm() * 16.0, 1.0);

	const uint32_t n	= static_cast<uint32_t>(points.size());

	// Super triangle.
	points.emplace_back(center.x() - 2.0 * radius, center.y() - radius);
	points.emplace_back(center.x() + 2.0 * radius, center.y() - radius);
	points.emplace_back(center.x(), center.y() + 2.0 * radius);

	std::vector<Triangle> triangles;
	triangles.push_back(makeTriangle(n, n + 1, n + 2, points));

	for (uint32_t i = 0; i < n; ++i)
	{
		std::vector<uint8_t> bad(triangles.size(), 0);

		struct BoundaryEdge
		{
			uint32_t a, b;
			uint32_t count = 0;
		};

		std::vector<BoundaryEdge> boundary;

		for (size_t t = 0; t < triangles.size(); ++t)
		{
			const Triangle& tri = triangles[t];

			if (!circumcircleContains(points[tri.a], points[tri.b], points[tri.c], points[i])) continue;

			bad[t]													 = 1;

			const std::array<std::pair<uint32_t, uint32_t>, 3> edges = {{{tri.a, tri.b}, {tri.b, tri.c}, {tri.c, tri.a}}};

			for (auto [a, b] : edges)
			{
				auto it = std::find_if(boundary.begin(),
									   boundary.end(),
									   [&](const BoundaryEdge& e) { return (e.a == a && e.b == b) || (e.a == b && e.b == a); });

				if (it == boundary.end())
					boundary.push_back({a, b, 1});
				else
					++it->count;
			}
		}

		std::vector<Triangle> next;
		next.reserve(triangles.size() + boundary.size());

		for (size_t t = 0; t < triangles.size(); ++t)
		{
			if (!bad[t]) next.push_back(triangles[t]);
		}

		for (const BoundaryEdge& edge : boundary)
		{
			if (edge.count != 1) continue;

			const Triangle tri = makeTriangle(edge.a, edge.b, i, points);

			if (std::abs(orient2d(points[tri.a], points[tri.b], points[tri.c])) > kEpsilon) next.push_back(tri);
		}

		triangles = std::move(next);
	}

	triangles.erase(std::remove_if(triangles.begin(),
								   triangles.end(),
								   [n](const Triangle& t) { return t.a >= n || t.b >= n || t.c >= n; }),
					triangles.end());

	return triangles;
}

bool pointInPolygon(const Point2& p, const std::vector<uint32_t>& polygon, const std::vector<Point2>& points)
{
	bool inside = false;

	for (size_t i = 0, j = polygon.size() - 1; i < polygon.size(); j = i++)
	{
		const Point2& a		  = points[polygon[i]];
		const Point2& b		  = points[polygon[j]];

		const bool intersects = ((a.y() > p.y()) != (b.y() > p.y())) &&
								(p.x() < (b.x() - a.x()) * (p.y() - a.y()) / (b.y() - a.y()) + a.x());

		if (intersects) inside = !inside;
	}

	return inside;
}

bool insideFace(const Point2& p,
				const std::vector<std::vector<uint32_t>>& outers,
				const std::vector<std::vector<uint32_t>>& holes,
				const std::vector<Point2>& points)
{
	bool insideOuter = false;

	for (const auto& polygon : outers)
	{
		if (polygon.size() >= 3 && pointInPolygon(p, polygon, points))
		{
			insideOuter = true;
			break;
		}
	}

	if (!insideOuter) return false;

	for (const auto& polygon : holes)
	{
		if (polygon.size() >= 3 && pointInPolygon(p, polygon, points)) return false;
	}

	return true;
}

bool segmentsIntersect(const Point2& a, const Point2& b, const Point2& c, const Point2& d)
{
	const double o1 = orient2d(a, b, c);
	const double o2 = orient2d(a, b, d);
	const double o3 = orient2d(c, d, a);
	const double o4 = orient2d(c, d, b);

	return ((o1 > kEpsilon && o2 < -kEpsilon) || (o1 < -kEpsilon && o2 > kEpsilon)) &&
		   ((o3 > kEpsilon && o4 < -kEpsilon) || (o3 < -kEpsilon && o4 > kEpsilon));
}

bool crossesBoundary(const Triangle& tri, const std::vector<Segment>& boundary, const std::vector<Point2>& points)
{
	const std::array<std::pair<uint32_t, uint32_t>, 3> edges = {{{tri.a, tri.b}, {tri.b, tri.c}, {tri.c, tri.a}}};

	for (const auto& [a, b] : edges)
	{
		for (const Segment& s : boundary)
		{
			// Edges sharing a vertex are allowed.
			if (a == s.a || a == s.b || b == s.a || b == s.b) continue;

			if (segmentsIntersect(points[a], points[b], points[s.a], points[s.b])) return true;
		}
	}

	return false;
}

}  // namespace

IndexedGeometry toIndexedGeometry(const brep::BrepStorage& brep)
{
	IndexedGeometry result;

	const auto points3d = brep.points();
	const auto vertices = brep.vertices();
	const auto wires	= brep.wires();
	const auto edges	= brep.edges();
	const auto planes	= brep.planes();

	for (uint32_t faceIdx = 0; faceIdx < brep.faces().size(); ++faceIdx)
	{
		const auto& face = brep.face(faceIdx);

		if (face.surfaceType != brep::SurfaceType::Plane) continue;

		if (face.surface >= planes.size()) continue;

		const auto& plane = planes[face.surface];

		Point3 origin(plane.origin.x(), plane.origin.y(), plane.origin.z());

		Point3 normal(plane.normal.x(), plane.normal.y(), plane.normal.z());

		const double normalLength = normal.norm();

		if (normalLength < kEpsilon) continue;

		normal /= normalLength;

		// Local orthonormal coordinate system.
		const Point3 helper = std::abs(normal.dot(Point3::UnitZ())) < 0.9 ? Point3::UnitZ() : Point3::UnitX();

		const Point3 u		= normal.cross(helper).normalized();
		const Point3 v		= normal.cross(u).normalized();

		std::vector<Point2> projected;
		std::vector<Point3> positions;

		std::vector<std::vector<uint32_t>> outers;
		std::vector<std::vector<uint32_t>> holes;

		std::vector<Segment> boundary;

		// Extract face contours.
		for (brep::Index wireIdx : brep.faceWires(faceIdx))
		{
			if (wireIdx >= wires.size()) continue;

			const bool inner = wires[wireIdx].inner;

			std::vector<uint32_t> contour;

			for (const brep::OrientedEdge oriented : brep.wireEdges(wireIdx))
			{
				if (!oriented.valid()) continue;

				const uint32_t edgeIdx = oriented.index();

				if (edgeIdx >= edges.size()) continue;

				const auto& edge		 = edges[edgeIdx];

				const uint32_t vertexIdx = oriented.reversed() ? edge.vertex1 : edge.vertex0;

				if (vertexIdx >= vertices.size()) continue;

				const uint32_t pointIdx = vertices[vertexIdx].point;

				if (pointIdx >= points3d.size()) continue;

				const auto& p = points3d[pointIdx].position;

				const Point3 position(p.x(), p.y(), p.z());

				// Remove consecutive duplicate vertices.
				if (!positions.empty() && (positions.back() - position).squaredNorm() < kEpsilon * kEpsilon) continue;

				const uint32_t localIdx = static_cast<uint32_t>(positions.size());

				positions.push_back(position);

				const Point3 relative = position - origin;

				projected.emplace_back(relative.dot(u), relative.dot(v));

				contour.push_back(localIdx);
			}

			// Remove duplicate closing point.
			if (contour.size() > 1)
			{
				const Point3 delta = positions[contour.front()] - positions[contour.back()];

				if (delta.squaredNorm() < kEpsilon * kEpsilon)
				{
					contour.pop_back();
					positions.pop_back();
					projected.pop_back();
				}
			}

			if (contour.size() < 3)
			{
				// Invalid contour.
				continue;
			}

			for (size_t i = 0; i < contour.size(); ++i)
			{
				boundary.push_back({contour[i], contour[(i + 1) % contour.size()]});
			}

			if (inner)
				holes.push_back(std::move(contour));
			else
				outers.push_back(std::move(contour));
		}

		if (outers.empty() || projected.size() < 3) continue;

		// Delaunay triangulation.
		std::vector<Triangle> triangles = delaunay(projected);

		// Filter triangles outside the face and inside holes.
		std::vector<Triangle> validTriangles;
		validTriangles.reserve(triangles.size());

		for (const Triangle& tri : triangles)
		{
			const Point2 centroid = (projected[tri.a] + projected[tri.b] + projected[tri.c]) / 3.0;

			if (!insideFace(centroid, outers, holes, projected)) continue;

			if (crossesBoundary(tri, boundary, projected)) continue;

			validTriangles.push_back(tri);
		}

		// Check the 16-bit index limit.
		constexpr size_t kMaxVertices = static_cast<size_t>(std::numeric_limits<unsigned short>::max()) + 1;

		if (result.vertices.size() + positions.size() > kMaxVertices)
		{
			throw std::length_error("IndexedGeometry exceeds 16-bit index limit");
		}

		const uint32_t base = static_cast<uint32_t>(result.vertices.size());

		// Append vertices.
		for (const Point3& p : positions)
		{
			result.vertices.emplace_back(p.x(), p.y(), p.z());
		}

		// Append indices.
		for (const Triangle& tri : validTriangles)
		{
			result.indices.push_back(static_cast<unsigned short>(base + tri.a));

			result.indices.push_back(static_cast<unsigned short>(base + tri.b));

			result.indices.push_back(static_cast<unsigned short>(base + tri.c));
		}
	}

	return result;
}
}  // namespace gs
#endif

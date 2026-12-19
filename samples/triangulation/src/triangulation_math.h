#ifndef TRIANGULATION_MATH_H
#define TRIANGULATION_MATH_H

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <map>
#include <set>
#include <utility>
#include <vector>

namespace gs::triangulation
{

inline constexpr double kEpsilon = 1.0e-9;

struct Point
{
	double x = 0.0;
	double y = 0.0;
};

struct Triangle
{
	int a = 0;
	int b = 0;
	int c = 0;
};

struct Edge
{
	int a  = 0;
	int b  = 0;

	Edge() = default;

	Edge(int p, int q) : a(std::min(p, q)), b(std::max(p, q)) {}

	bool operator<(const Edge& rhs) const { return a < rhs.a || (a == rhs.a && b < rhs.b); }

	bool operator==(const Edge& rhs) const { return a == rhs.a && b == rhs.b; }
};

struct Mesh
{
	std::vector<Point> points;
	std::vector<Triangle> triangles;
	std::vector<Edge> boundary;
	std::vector<Edge> constraints;
};

inline double orient(const Point& a, const Point& b, const Point& c)
{
	return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
}

inline double distanceSquared(const Point& a, const Point& b)
{
	const double dx = a.x - b.x;
	const double dy = a.y - b.y;
	return dx * dx + dy * dy;
}

inline bool pointInTriangle(const Point& p, const Point& a, const Point& b, const Point& c)
{
	const double d1		   = orient(a, b, p);
	const double d2		   = orient(b, c, p);
	const double d3		   = orient(c, a, p);

	const bool hasNegative = d1 < -kEpsilon || d2 < -kEpsilon || d3 < -kEpsilon;

	const bool hasPositive = d1 > kEpsilon || d2 > kEpsilon || d3 > kEpsilon;

	return !(hasNegative && hasPositive);
}

inline Triangle makeCCW(const std::vector<Point>& points, int a, int b, int c)
{
	if (orient(points[a], points[b], points[c]) < 0.0) std::swap(b, c);

	return {a, b, c};
}

inline bool circumcircleContains(const Point& p, const Point& a, const Point& b, const Point& c)
{
	const double ax			 = a.x - p.x;
	const double ay			 = a.y - p.y;
	const double bx			 = b.x - p.x;
	const double by			 = b.y - p.y;
	const double cx			 = c.x - p.x;
	const double cy			 = c.y - p.y;

	const double determinant = (ax * ax + ay * ay) * (bx * cy - cx * by) - (bx * bx + by * by) * (ax * cy - cx * ay) +
							   (cx * cx + cy * cy) * (ax * by - bx * ay);

	return orient(a, b, c) > 0.0 ? determinant > kEpsilon : determinant < -kEpsilon;
}

inline bool segmentsIntersect(const Point& a, const Point& b, const Point& c, const Point& d)
{
	const double abC = orient(a, b, c);
	const double abD = orient(a, b, d);
	const double cdA = orient(c, d, a);
	const double cdB = orient(c, d, b);

	return ((abC > kEpsilon && abD < -kEpsilon) || (abC < -kEpsilon && abD > kEpsilon)) &&
		   ((cdA > kEpsilon && cdB < -kEpsilon) || (cdA < -kEpsilon && cdB > kEpsilon));
}

inline std::vector<Edge> triangleEdges(const std::vector<Triangle>& triangles)
{
	std::vector<Edge> result;
	result.reserve(triangles.size() * 3);

	for (const auto& t : triangles)
	{
		result.emplace_back(t.a, t.b);
		result.emplace_back(t.b, t.c);
		result.emplace_back(t.c, t.a);
	}

	std::sort(result.begin(), result.end());
	result.erase(std::unique(result.begin(), result.end()), result.end());
	return result;
}

// ------------------------------------------------------------
// EAR CLIPPING
// Input polygon must be simple and ordered around its boundary.
// ------------------------------------------------------------

inline Mesh earClipping(const std::vector<Point>& polygon)
{
	Mesh mesh;
	mesh.points = polygon;

	const int n = static_cast<int>(polygon.size());
	if (n < 3) return mesh;

	std::vector<int> indices(n);
	for (int i = 0; i < n; ++i)
		indices[i] = i;

	double area = 0.0;
	for (int i = 0; i < n; ++i)
	{
		const auto& a = polygon[i];
		const auto& b = polygon[(i + 1) % n];
		area += a.x * b.y - b.x * a.y;
	}

	if (area < 0.0) std::reverse(indices.begin(), indices.end());

	while (indices.size() > 3)
	{
		bool clipped = false;

		for (std::size_t i = 0; i < indices.size(); ++i)
		{
			const int ia  = indices[(i + indices.size() - 1) % indices.size()];
			const int ib  = indices[i];
			const int ic  = indices[(i + 1) % indices.size()];

			const auto& a = polygon[ia];
			const auto& b = polygon[ib];
			const auto& c = polygon[ic];

			if (orient(a, b, c) <= kEpsilon) continue;

			bool containsVertex = false;

			for (const int index : indices)
			{
				if (index == ia || index == ib || index == ic) continue;

				if (pointInTriangle(polygon[index], a, b, c))
				{
					containsVertex = true;
					break;
				}
			}

			if (containsVertex) continue;

			mesh.triangles.push_back({ia, ib, ic});
			indices.erase(indices.begin() + static_cast<std::ptrdiff_t>(i));
			clipped = true;
			break;
		}

		// Degenerate or self-intersecting input: stop safely.
		if (!clipped) break;
	}

	if (indices.size() == 3) mesh.triangles.push_back({indices[0], indices[1], indices[2]});

	for (int i = 0; i < n; ++i)
		mesh.boundary.emplace_back(i, (i + 1) % n);

	return mesh;
}

// ------------------------------------------------------------
// DELAUNAY — Bowyer-Watson
// ------------------------------------------------------------

inline Mesh delaunay(const std::vector<Point>& input)
{
	Mesh mesh;
	mesh.points		= input;

	const int count = static_cast<int>(input.size());
	if (count < 3) return mesh;

	double minX = input[0].x;
	double maxX = input[0].x;
	double minY = input[0].y;
	double maxY = input[0].y;

	for (const auto& p : input)
	{
		minX = std::min(minX, p.x);
		maxX = std::max(maxX, p.x);
		minY = std::min(minY, p.y);
		maxY = std::max(maxY, p.y);
	}

	const double span = std::max(maxX - minX, maxY - minY);
	if (span <= kEpsilon) return mesh;

	const double cx = (minX + maxX) * 0.5;
	const double cy = (minY + maxY) * 0.5;
	const double r	= span * 32.0;

	mesh.points.push_back({cx - 2.0 * r, cy - r});
	mesh.points.push_back({cx, cy + 2.0 * r});
	mesh.points.push_back({cx + 2.0 * r, cy - r});

	const int s0 = count;
	const int s1 = count + 1;
	const int s2 = count + 2;

	std::vector<Triangle> triangles;
	triangles.push_back(makeCCW(mesh.points, s0, s1, s2));

	for (int p = 0; p < count; ++p)
	{
		std::vector<bool> bad(triangles.size(), false);
		std::map<Edge, int> edgeCounts;

		for (std::size_t i = 0; i < triangles.size(); ++i)
		{
			const auto& t = triangles[i];

			if (!circumcircleContains(mesh.points[p], mesh.points[t.a], mesh.points[t.b], mesh.points[t.c])) continue;

			bad[i] = true;
			++edgeCounts[Edge(t.a, t.b)];
			++edgeCounts[Edge(t.b, t.c)];
			++edgeCounts[Edge(t.c, t.a)];
		}

		std::vector<Triangle> kept;
		kept.reserve(triangles.size() + edgeCounts.size());

		for (std::size_t i = 0; i < triangles.size(); ++i)
		{
			if (!bad[i]) kept.push_back(triangles[i]);
		}

		for (const auto& [edge, uses] : edgeCounts)
		{
			if (uses != 1) continue;

			const auto t = makeCCW(mesh.points, edge.a, edge.b, p);

			if (std::abs(orient(mesh.points[t.a], mesh.points[t.b], mesh.points[t.c])) > kEpsilon) kept.push_back(t);
		}

		triangles = std::move(kept);
	}

	for (const auto& t : triangles)
	{
		if (t.a < count && t.b < count && t.c < count) mesh.triangles.push_back(t);
	}

	mesh.points.resize(count);
	mesh.boundary = triangleEdges(mesh.triangles);
	return mesh;
}

// ------------------------------------------------------------
// CONSTRAINED DELAUNAY
// Starts from Delaunay and attempts to recover constrained edges
// by flipping intersecting internal edges.
// ------------------------------------------------------------

inline bool flipEdge(Mesh& mesh, const Edge& edge, const Edge& constraint)
{
	int first	  = -1;
	int second	  = -1;
	int oppositeA = -1;
	int oppositeB = -1;

	for (std::size_t i = 0; i < mesh.triangles.size(); ++i)
	{
		const auto& t		 = mesh.triangles[i];

		const int vertices[] = {t.a, t.b, t.c};
		bool hasA			 = false;
		bool hasB			 = false;
		int opposite		 = -1;

		for (const int v : vertices)
		{
			if (v == edge.a)
				hasA = true;
			else if (v == edge.b)
				hasB = true;
			else
				opposite = v;
		}

		if (hasA && hasB)
		{
			if (first < 0)
			{
				first	  = static_cast<int>(i);
				oppositeA = opposite;
			}
			else
			{
				second	  = static_cast<int>(i);
				oppositeB = opposite;
				break;
			}
		}
	}

	if (first < 0 || second < 0) return false;

	if (oppositeA == oppositeB) return false;

	const auto& a = mesh.points[edge.a];
	const auto& b = mesh.points[edge.b];
	const auto& c = mesh.points[oppositeA];
	const auto& d = mesh.points[oppositeB];

	if (!segmentsIntersect(a, b, c, d)) return false;

	if (std::abs(orient(c, d, a)) <= kEpsilon || std::abs(orient(c, d, b)) <= kEpsilon) return false;

	mesh.triangles[first]  = makeCCW(mesh.points, oppositeA, oppositeB, edge.a);

	mesh.triangles[second] = makeCCW(mesh.points, oppositeB, oppositeA, edge.b);

	return true;
}

inline Mesh constrainedDelaunay(const std::vector<Point>& points, const std::vector<Edge>& constraints)
{
	Mesh mesh		 = delaunay(points);
	mesh.constraints = constraints;

	for (const auto& constraint : constraints)
	{
		if (constraint.a < 0 || constraint.b < 0 || constraint.a >= static_cast<int>(points.size()) ||
			constraint.b >= static_cast<int>(points.size()))
			continue;

		// Repeatedly flip edges intersecting the requested segment.
		// The iteration limit prevents non-terminating recovery on
		// degenerate or unsupported input.
		const std::size_t limit = std::max<std::size_t>(32, mesh.triangles.size() * 8);

		for (std::size_t iteration = 0; iteration < limit; ++iteration)
		{
			const auto edges = triangleEdges(mesh.triangles);

			if (std::find(edges.begin(), edges.end(), constraint) != edges.end()) break;

			bool changed = false;

			for (const auto& edge : edges)
			{
				if (edge == constraint) continue;

				if (edge.a == constraint.a || edge.a == constraint.b || edge.b == constraint.a || edge.b == constraint.b) continue;

				if (segmentsIntersect(points[constraint.a], points[constraint.b], points[edge.a], points[edge.b]) &&
					flipEdge(mesh, edge, constraint))
				{
					changed = true;
					break;
				}
			}

			if (!changed) break;
		}
	}

	mesh.boundary = triangleEdges(mesh.triangles);
	return mesh;
}

// ------------------------------------------------------------
// ADVANCING FRONT — convex polygon demonstration.
// Triangles are added by advancing from the first boundary vertex.
// This is a simplified educational front, not a general-purpose
// advancing-front mesher.
// ------------------------------------------------------------

inline Mesh advancingFront(const std::vector<Point>& polygon)
{
	Mesh mesh;
	mesh.points = polygon;

	const int n = static_cast<int>(polygon.size());
	if (n < 3) return mesh;

	for (int i = 1; i < n - 1; ++i)
	{
		mesh.triangles.push_back(makeCCW(mesh.points, 0, i, i + 1));
	}

	for (int i = 0; i < n; ++i)
		mesh.boundary.emplace_back(i, (i + 1) % n);

	return mesh;
}

// ------------------------------------------------------------
// ADAPTIVE TESSELLATION
// Recursively splits triangles around their centroid.
// ------------------------------------------------------------

inline void subdivideTriangle(Mesh& mesh, const Triangle& triangle, int depth, int maxDepth, double threshold)
{
	const auto& a		 = mesh.points[triangle.a];
	const auto& b		 = mesh.points[triangle.b];
	const auto& c		 = mesh.points[triangle.c];

	const double longest = std::max({distanceSquared(a, b), distanceSquared(b, c), distanceSquared(c, a)});

	if (depth >= maxDepth || longest <= threshold * threshold)
	{
		mesh.triangles.push_back(triangle);
		return;
	}

	const int center = static_cast<int>(mesh.points.size());

	mesh.points.push_back({(a.x + b.x + c.x) / 3.0, (a.y + b.y + c.y) / 3.0});

	subdivideTriangle(mesh, {triangle.a, triangle.b, center}, depth + 1, maxDepth, threshold);

	subdivideTriangle(mesh, {triangle.b, triangle.c, center}, depth + 1, maxDepth, threshold);

	subdivideTriangle(mesh, {triangle.c, triangle.a, center}, depth + 1, maxDepth, threshold);
}

inline Mesh adaptiveTessellation(const std::vector<Point>& polygon, int maxDepth = 2, double threshold = 0.75)
{
	Mesh base = earClipping(polygon);

	Mesh result;
	result.points	= base.points;
	result.boundary = base.boundary;

	for (const auto& triangle : base.triangles)
	{
		subdivideTriangle(result, triangle, 0, std::max(0, maxDepth), std::max(kEpsilon, threshold));
	}

	return result;
}

}  // namespace gs::triangulation

#endif
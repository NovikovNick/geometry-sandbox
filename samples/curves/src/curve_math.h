/**
 * @file curve_math.h
 * @brief helper functions for curve sample
 * @author MetalHeart
 */
#ifndef CURVE_SAMPLE_MATH_H
#define CURVE_SAMPLE_MATH_H

#include "core/math.h"
#include "core/types.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <span>
#include <stdexcept>
#include <vector>

namespace gs::curves
{
inline constexpr float kEpsilon = 1.0e-6F;

struct CurveSample
{
	Vec3 position = Vec3::Zero();
	Vec3 d1		  = Vec3::Zero();
	Vec3 d2		  = Vec3::Zero();
	Vec3 d3		  = Vec3::Zero();
};

struct DifferentialFrame
{
	Vec3 tangent			= Vec3::Zero();
	Vec3 normal				= Vec3::Zero();
	Vec3 binormal			= Vec3::Zero();

	float speed				= 0.0F;
	float curvature			= 0.0F;
	float torsion			= 0.0F;

	float radiusOfCurvature = std::numeric_limits<float>::infinity();

	Vec3 osculatingCenter	= Vec3::Zero();

	bool regular			= false;
	bool definedNormal		= false;
};

inline Vec3 safeNormalize(const Vec3& v)
{
	const float n	= v.norm();
	const Vec3 zero = Vec3::Zero();
	return n > kEpsilon ? v / n : zero;
}

inline float clamp01(float u)
{
	return std::clamp(u, 0.0F, 1.0F);
}

// ------------------------------------------------------------
// BEZIER
// ------------------------------------------------------------

/**
 * Bernstein basis polynomial.
 *
 * B(i,p)(u) = C(p,i) * u^i * (1-u)^(p-i)
 */
inline float bernstein(int i, int p, float u)
{
	if (i < 0 || i > p) return 0.0F;

	u		 = clamp01(u);

	double c = 1.0;

	for (int j = 1; j <= i; ++j)
		c = c * (p - j + 1) / j;

	return static_cast<float>(c * std::pow(u, i) * std::pow(1.0F - u, p - i));
}

/**
 * Arbitrary-degree Bezier curve.
 *
 * Evaluated using de Casteljau algorithm.
 */
inline Vec3 evaluateBezier(std::span<const Vec3> controlPoints, float u)
{
	if (controlPoints.empty()) return Vec3::Zero();

	std::vector<Vec3> work(controlPoints.begin(), controlPoints.end());

	u = clamp01(u);

	for (std::size_t n = work.size(); n > 1; --n)
	{
		for (std::size_t i = 0; i + 1 < n; ++i)
		{
			work[i] = (1.0F - u) * work[i] + u * work[i + 1];
		}
	}

	return work[0];
}

// ------------------------------------------------------------
// B-SPLINE / NURBS
// ------------------------------------------------------------

/**
 * Find knot span.
 *
 * Implements the standard binary-search span algorithm.
 */
inline int findSpan(int n, int p, float u, std::span<const float> knots)
{
	if (u >= knots[n + 1]) return n;

	if (u <= knots[p]) return p;

	int low	 = p;
	int high = n + 1;
	int mid	 = (low + high) / 2;

	while (u < knots[mid] || u >= knots[mid + 1])
	{
		if (u < knots[mid])
			high = mid;
		else
			low = mid;

		mid = (low + high) / 2;
	}

	return mid;
}

/**
 * Cox-de Boor basis functions.
 *
 * Returns p+1 local basis values.
 */
inline std::vector<float> basisFunctions(int span, float u, int p, std::span<const float> knots)
{
	std::vector<float> N(p + 1, 0.0F);
	std::vector<float> left(p + 1);
	std::vector<float> right(p + 1);

	N[0] = 1.0F;

	for (int j = 1; j <= p; ++j)
	{
		left[j]		= u - knots[span + 1 - j];

		right[j]	= knots[span + j] - u;

		float saved = 0.0F;

		for (int r = 0; r < j; ++r)
		{
			const float denominator = right[r + 1] + left[j - r];

			const float temp		= std::abs(denominator) > kEpsilon ? N[r] / denominator : 0.0F;

			N[r]					= saved + right[r + 1] * temp;

			saved					= left[j - r] * temp;
		}

		N[j] = saved;
	}

	return N;
}

struct Spline
{
	std::vector<Vec3> controlPoints;

	std::vector<float> knots;

	// Empty weights means ordinary B-spline.
	std::vector<float> weights;

	int degree = 3;

	bool valid() const
	{
		const int n = static_cast<int>(controlPoints.size()) - 1;

		if (degree < 1 || n < degree) return false;

		if (knots.size() != controlPoints.size() + static_cast<std::size_t>(degree) + 1)
		{
			return false;
		}

		if (!std::is_sorted(knots.begin(), knots.end())) return false;

		if (!weights.empty() && weights.size() != controlPoints.size())
		{
			return false;
		}

		for (float w : weights)
		{
			if (!(w > 0.0F) || !std::isfinite(w)) return false;
		}

		return knots[degree] < knots[controlPoints.size()];
	}

	float domainStart() const { return knots[degree]; }

	float domainEnd() const { return knots[controlPoints.size()]; }
};

/**
 * Creates clamped uniform knot vector.
 *
 * Example:
 *
 * degree = 3
 * control points = 5
 *
 * U = [0,0,0,0, 0.5, 1,1,1,1]
 */
inline std::vector<float> makeClampedUniformKnots(std::size_t count, int degree)
{
	if (degree < 1 || count < static_cast<std::size_t>(degree + 1))
	{
		throw std::invalid_argument("Invalid control point count or degree");
	}

	const std::size_t m = count + degree + 1;

	std::vector<float> U(m, 0.0F);

	const std::size_t interior = count - degree - 1;

	for (std::size_t j = 1; j <= interior; ++j)
	{
		U[degree + j] = static_cast<float>(j) / static_cast<float>(interior + 1);
	}

	for (std::size_t i = count; i < m; ++i)
		U[i] = 1.0F;

	return U;
}

/**
 * Rational B-spline evaluation.
 *
 * NURBS:
 *
 * C(u) =
 *   sum(N[i,p](u) * w[i] * P[i])
 *   --------------------------------
 *   sum(N[i,p](u) * w[i])
 *
 * If weights are empty, all weights equal 1.
 */
inline Vec3 evaluateSpline(const Spline& spline, float u)
{
	if (!spline.valid()) throw std::invalid_argument("Invalid spline");

	u				  = std::clamp(u, spline.domainStart(), spline.domainEnd());

	const int n		  = static_cast<int>(spline.controlPoints.size()) - 1;

	const int span	  = findSpan(n, spline.degree, u, spline.knots);

	const auto N	  = basisFunctions(span, u, spline.degree, spline.knots);

	Vec3 numerator	  = Vec3::Zero();
	float denominator = 0.0F;

	for (int j = 0; j <= spline.degree; ++j)
	{
		const int i				= span - spline.degree + j;

		const float weight		= spline.weights.empty() ? 1.0F : spline.weights[i];

		const float coefficient = N[j] * weight;

		numerator += coefficient * spline.controlPoints[i];

		denominator += coefficient;
	}

	if (std::abs(denominator) < kEpsilon) throw std::domain_error("NURBS denominator is zero");

	return numerator / denominator;
}

// ------------------------------------------------------------
// NUMERICAL DIFFERENTIATION
// ------------------------------------------------------------

/**
 * Numerical derivatives.
 *
 * Position is evaluated exactly.
 * First, second and third derivatives are approximated
 * using finite differences.
 *
 * For production CAD applications, replace this with
 * analytic derivatives of the rational basis functions.
 */
template <class Evaluator>
inline CurveSample sampleNumerically(Evaluator&& evaluate, float u, float domainStart, float domainEnd)
{
	CurveSample result;

	result.position = evaluate(u);

	const float h	= std::max((domainEnd - domainStart) * 1.0e-3F, 1.0e-5F);

	if (u - 2.0F * h >= domainStart && u + 2.0F * h <= domainEnd)
	{
		const Vec3 fm = evaluate(u - h);
		const Vec3 fp = evaluate(u + h);

		result.d1	  = (fp - fm) / (2.0F * h);

		result.d2	  = (fp - 2.0F * result.position + fm) / (h * h);

		result.d3	  = (evaluate(u + 2.0F * h) - 2.0F * fp + 2.0F * fm - evaluate(u - 2.0F * h)) / (2.0F * h * h * h);
	}
	else
	{
		const float a = std::max(domainStart, u - h);

		const float b = std::min(domainEnd, u + h);

		result.d1	  = (evaluate(b) - evaluate(a)) / std::max(b - a, kEpsilon);
	}

	return result;
}

// ------------------------------------------------------------
// DIFFERENTIAL GEOMETRY
// ------------------------------------------------------------

/**
 * Frenet frame.
 *
 * T = C' / |C'|
 *
 * B = (C' x C'') / |C' x C''|
 *
 * N = B x T
 */
inline DifferentialFrame differentialFrame(const CurveSample& sample)
{
	DifferentialFrame frame;

	const float speed = sample.d1.norm();

	frame.speed		  = speed;

	if (speed <= kEpsilon) return frame;

	frame.regular		  = true;

	frame.tangent		  = sample.d1 / speed;

	const Vec3 cross	  = sample.d1.cross(sample.d2);

	const float crossNorm = cross.norm();

	frame.curvature		  = crossNorm / (speed * speed * speed);

	if (crossNorm > kEpsilon)
	{
		frame.binormal		= cross / crossNorm;

		frame.normal		= frame.binormal.cross(frame.tangent).normalized();

		frame.definedNormal = true;

		frame.torsion		= cross.dot(sample.d3) / (crossNorm * crossNorm);

		if (frame.curvature > kEpsilon)
		{
			frame.radiusOfCurvature = 1.0F / frame.curvature;

			frame.osculatingCenter	= sample.position + frame.normal * frame.radiusOfCurvature;
		}
	}

	return frame;
}

// ------------------------------------------------------------
// CATMULL-ROM
// ------------------------------------------------------------

inline Vec3 evaluateCatmullRom(const Vec3& p0, const Vec3& p1, const Vec3& p2, const Vec3& p3, float u, float tension = 0.0F)
{
	u			   = clamp01(u);

	const float t  = (1.0F - tension) * 0.5F;

	const float u2 = u * u;
	const float u3 = u2 * u;

	return (2 * u3 - 3 * u2 + 1) * p1 + (u3 - 2 * u2 + u) * t * (p2 - p0) + (-2 * u3 + 3 * u2) * p2 + (u3 - u2) * t * (p3 - p1);
}

// ------------------------------------------------------------
// HERMITE
// ------------------------------------------------------------

inline Vec3 evaluateHermite(const Vec3& p0, const Vec3& m0, const Vec3& p1, const Vec3& m1, float u)
{
	u			   = clamp01(u);

	const float u2 = u * u;
	const float u3 = u2 * u;

	return (2 * u3 - 3 * u2 + 1) * p0 + (u3 - 2 * u2 + u) * m0 + (-2 * u3 + 3 * u2) * p1 + (u3 - u2) * m1;
}

}  // namespace gs::curves

#endif

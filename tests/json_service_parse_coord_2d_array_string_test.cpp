

#include <gtest/gtest.h>

#include "config/configuration.h"
#include "core/json_service.h"
#include "core/log_manager.h"
#include "core/settings.h"

#include <span>
#include <vector>

namespace gs
{
namespace
{
auto& getTestDependencyInjectionContext()
{
	static auto ctx = []()
	{
		return boost::di::make_injector(bind<Settings>(),  //
										bind<ILogManager, LogManager>(),
										bind<IJsonService, JsonService>());
	}();
	return ctx;
};
}  // namespace

TEST(parseCoord2dArrayString, parse_ratio_numbers)
{
	// arrange
	auto& ctx					= getTestDependencyInjectionContext();
	const IJsonService& service = ctx.create<const IJsonService&>();
	std::string input			= "[[3,42],[-4,0.5]]";
	std::vector<Vec2> points;

	// act
	service.parseCoord2dArrayString(input, points);

	// assert
	EXPECT_EQ(2, points.size());
	EXPECT_EQ(3, points[0].x());
	EXPECT_EQ(42, points[0].y());
	EXPECT_EQ(-4, points[1].x());
	EXPECT_EQ(0.5, points[1].y());
}

TEST(parseCoord2dArrayString, parse_with_spaces)
{
	// arrange
	auto& ctx					= getTestDependencyInjectionContext();
	const IJsonService& service = ctx.create<const IJsonService&>();
	std::string input			= "  [  [  3  ,  0  ]  ,  [  -4  ,  0.5  ]  ]  ";
	std::vector<Vec2> points;

	// act
	service.parseCoord2dArrayString(input, points);

	// assert
	EXPECT_EQ(2, points.size());
	EXPECT_EQ(3, points[0].x());
	EXPECT_EQ(0, points[0].y());
	EXPECT_EQ(-4, points[1].x());
	EXPECT_EQ(0.5, points[1].y());
}
}  // namespace gs

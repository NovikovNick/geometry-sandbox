/**
 * @file bind.h
 * @brief Dependency injection binding helpers
 */
#ifndef GEOMETRY_SANDBOX_CONFIG_BIND_H
#define GEOMETRY_SANDBOX_CONFIG_BIND_H

#include "boost/di.hpp"

namespace gs
{
template <typename Implementation>
constexpr auto bind()
{
	return boost::di::bind<Implementation>.in(boost::di::singleton);
}

template <typename Interface, typename Impl>
constexpr auto bind()
{
	return boost::di::bind<Interface>.template to<Impl>().in(boost::di::singleton);
}
}  // namespace gs
#endif	// GEOMETRY_SANDBOX_CONFIG_BIND_H

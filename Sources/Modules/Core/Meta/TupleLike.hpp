#pragma once

#include "Core/Build/Namespace.hpp"

#include <tuple>

BEGIN_RUKEN_NAMESPACE

// This does not test for the actual definition of the standard but should be good enough for most cases
// https://en.cppreference.com/cpp/utility/tuple/tuple-like
template<typename TType>
concept TupleLike = requires(TType in_tuple) {
	std::tuple_size<std::remove_cvref_t<TType>>::value;
	std::get<0>(in_tuple);
};

END_RUKEN_NAMESPACE
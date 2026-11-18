#pragma once

#include "Core/Build/Namespace.hpp"

#include <tuple>

BEGIN_RUKEN_NAMESPACE

template <typename TFunc, typename TTupleLike>
concept TupleLikeCallable = requires(TTupleLike in_tuple, TFunc&& in_func) {
	std::apply(in_func, in_tuple);
};

END_RUKEN_NAMESPACE
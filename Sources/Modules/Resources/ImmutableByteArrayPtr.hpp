#pragma once

#include <memory>
#include <vector>

#include "Core/Types/FundamentalTypes.hpp"

BEGIN_RUKEN_NAMESPACE

/// @brief Due to the highly asynchronous nature of resource and asset management,
///        data lifetime can be a bit tricky to get right without copying things left and right.
using ImmutableByteArrayPtr = std::shared_ptr<std::vector<RkByte> const>;

inline ImmutableByteArrayPtr MakeImmutableByteArrayPtr(std::vector<RkByte>&& in_data) noexcept
{ return std::make_shared<std::vector<RkByte> const>(std::forward<std::vector<RkByte>>(in_data)); }


END_RUKEN_NAMESPACE
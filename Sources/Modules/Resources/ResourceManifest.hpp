#pragma once

#include "Resources/IResourceData.hpp"
#include "Resources/ResourceLoadNotification.hpp"

#include <atomic>
#include <memory>

BEGIN_RUKEN_NAMESPACE

struct ResourceManifest
{
	/// @brief Atomic void pointer to the resource.
	std::atomic<ResourcePtr<>> resource_ptr {nullptr};

	/// @brief Triggered when loading or reloading is done. Can be awaited.
	ResourceLoadNotification   load_notification {};
};

END_RUKEN_NAMESPACE
#pragma once

#include "Resources/ResourceManager.hpp"

BEGIN_RUKEN_NAMESPACE

template<typename TLoader> requires std::is_base_of_v<ResourceLoader, TLoader>
RkVoid ResourceManager::ProvideLoader() noexcept
{
	m_loaders.emplace_back(std::make_unique<TLoader>());
}

template<CResourceData TResource>
ResourceHandle<TResource> ResourceManager::Request(FilePath const& in_file_path)
{
	ResourceManifest* manifest;
	std::size_t	const hash {std::hash<FilePath>()(in_file_path)};

	auto deleter = [this, hash](ResourceManifest*) {
		std::lock_guard lock(m_manifests_mutex);
		m_manifests.erase(hash);
	};

	// Check if the handle already exists
	{
		std::lock_guard lock(m_manifests_mutex);

		if (m_manifests.contains(hash))
			return ResourceHandle<TResource>(std::shared_ptr<ResourceManifest>(&m_manifests.at(hash), deleter));

		manifest = &m_manifests[hash];
	}

	// Start loading from disk if not
	AsyncLoad(manifest, in_file_path);

	return ResourceHandle<TResource>(std::shared_ptr<ResourceManifest>(manifest, deleter));
}

template<CResourceData TResource>
ResourceHandle<TResource> ResourceManager::ProvideResource(FilePath const& in_file_path, ResourcePtr<TResource> in_resource)
{
	ResourceManifest* manifest;
	std::size_t	const hash {std::hash<FilePath>()(in_file_path)};

	// Fetching the manifest
	{
		std::lock_guard lock(m_manifests_mutex);
		manifest = &m_manifests[hash];
	}

	// Atomic exchange of the resource pointer + load notification
	manifest->resource_ptr     .exchange(in_resource, std::memory_order_relaxed);
	manifest->load_notification.Trigger();

	return ResourceHandle<TResource>(std::shared_ptr<ResourceManifest>(manifest, [this, hash](ResourceManifest*) {
		std::lock_guard lock(m_manifests_mutex);
		m_manifests.erase(hash);
	}));
}

END_RUKEN_NAMESPACE

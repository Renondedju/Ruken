#include "Resources/ResourceManager.hpp"

#include "Debug/Logging/Logger.hpp"
#include "Resources/ResourceHandle.hpp"
#include "Filesystem/Filesystem.hpp"

USING_RUKEN_NAMESPACE

ResourceManager::ResourceManager(ServiceProvider& in_provider) noexcept:
	Service {in_provider, typeid(ResourceManager)}
{}

RkVoid ResourceManager::ProvideResource(FilePath const& in_file_path, ImmutableByteArrayPtr const in_data)
{
	ResourceManifest* manifest;

	// Fetching the manifest
	{
		std::lock_guard lock(m_manifests_mutex);
		manifest = &m_manifests[std::hash<FilePath>()(in_file_path)];
	}

	// Loading from RAM
	AsyncLoad(manifest, in_file_path, in_data);
}

ResourceLoader* ResourceManager::GetCompatibleLoader(std::filesystem::path const& in_extension) const
{
	// TODO: Use unordered map ?
	std::string const in_str {in_extension.generic_string()};
	for (auto const& current : m_loaders)
		for (auto const& extension : current->SupportedExtensions())
			if (extension == in_str)
				return current.get();

	return nullptr;
}

IOTask<RkVoid> ResourceManager::AsyncLoad(ResourceManifest* in_manifest,
									      FilePath   const  in_filepath) const noexcept
{
	Filesystem*	 filesystem {m_service_provider.LocateService<Filesystem>()};
	RUKEN_ASSERT(filesystem, "Cannot load resources without a filesystem.");

	std::vector<RkByte> data {};

	try
	{
		FileHandle const file(filesystem->Open(in_filepath, EOpenMode::R_Only));
		data.resize(file->GetFileSize());

		co_await file->Read(data.data(), {}, data.size());

		AsyncLoad(in_manifest, in_filepath, MakeImmutableByteArrayPtr(std::move(data)));
	}
	catch (...)
	{
		if (Logger const* logger {m_service_provider.LocateService<Logger>()}; logger)
			logger->Exception(service_name, "Failed to load the resource named {}", in_filepath.ToString());
	}
}

IOTask<RkVoid> ResourceManager::AsyncLoad(ResourceManifest*		      in_manifest,
									      FilePath			    const in_filepath,
									      ImmutableByteArrayPtr const in_data) const noexcept
{
	try
	{
		ResourceLoader const* loader {GetCompatibleLoader(in_filepath.path.extension())};
		if (!loader)
			throw Exception(std::format("Attempted to load a resource named '{}' but there is no compatible loader.", in_filepath.ToString()));

		ResourcePtr const resource {co_await loader->Load(LoadContext {
			.services  = m_service_provider,
			.file_path = in_filepath,
			.data      = in_data
		})};

		in_manifest->resource_ptr	  .exchange(resource, std::memory_order_relaxed);
		in_manifest->load_notification.Trigger();
	}
	catch (...)
	{
		in_manifest->load_notification.Trigger(std::current_exception());

		if (Logger const* logger {m_service_provider.LocateService<Logger>()}; logger)
			logger->Exception(service_name, "Failed to load the resource named {}", in_filepath.ToString());
	}
}

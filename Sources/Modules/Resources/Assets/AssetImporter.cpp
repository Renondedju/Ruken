#include "Resources/Assets/AssetImporter.hpp"

#include "Core/JobSystem/Awaitables/Primitives/ParallelForEach.hpp"
#include "Filesystem/Filesystem.hpp"
#include "Resources/IResourceData.hpp"

USING_RUKEN_NAMESPACE

AssetImporter::AssetImporter(ServiceProvider& in_provider) noexcept:
	Service {in_provider, typeid(AssetImporter)}
{}

IOTask<RkVoid> AssetImporter::Import(FilePath const in_file_path) const noexcept
{
	// --- 1. Setup & safety
	std::filesystem::path const& extension  {in_file_path.path.extension()};
	Importer*					 importer   {GetCompatibleImporter(extension)};
	Filesystem*					 filesystem {m_service_provider.LocateService<Filesystem>()};

	RUKEN_ASSERT(filesystem, "Cannot import assets without a filesystem");

	if (!importer)
		throw Exception(std::format("There is no available importer for the '{}' file extension.", extension.generic_string()));

	// --- 2. Import
	ImportContext context {
		.services   = m_service_provider,
		.asset_file = filesystem->Open(in_file_path, EOpenMode::R_Only),
		.resources  = {} // To be filled by the importer
	};

	if (auto const* logger {m_service_provider.LocateService<Logger>()})
		logger->Info(service_name, "Importing file named {}", in_file_path.ToString());

	co_await importer->Import(context);

	// --- 3. Writing back to disk.

	// Files handles are opened outside the async write loop to keep them alive during the process.
	auto file_handles {std::ranges::to<std::vector>(std::views::transform(context.resources, [&](auto const& in_resource) {
		return filesystem->Open(in_resource.path, EOpenMode::RW_CreateAndErase);
	}))};

	co_await ParallelForeach(std::views::zip(file_handles, context.resources),
		[&](FileHandle const& in_handle, ImportContext::ResourceData const& in_data) -> IOTask<RkSize> {
			return in_handle->Write(in_data.data.data(), {}, in_data.data.size());
	});
}

AssetImporter::Importer* AssetImporter::GetCompatibleImporter(std::filesystem::path const& in_extension) const
{
	std::string const in_str {in_extension.generic_string()};
	for (auto const& current : m_importers)
		for (auto const& extension : current->SupportedExtensions())
			if (extension == in_str)
				return current.get();

	return nullptr;
}

#include "Resources/Assets/AssetImporter.hpp"

#include "ResourceManager.hpp"
#include "Core/JobSystem/Awaitables/Primitives/ParallelForEach.hpp"
#include "Filesystem/Filesystem.hpp"
#include "Resources/IResourceData.hpp"

USING_RUKEN_NAMESPACE

AssetImporter::AssetImporter(ServiceProvider& in_provider) noexcept:
	Service {in_provider, typeid(AssetImporter)}
{}

IOTask<RkVoid> AssetImporter::Import(FilePath const in_file_path, RkBool const in_load_resources) const noexcept
{
	// --- 1. Setup & safety
	Filesystem*	 filesystem {m_service_provider.LocateService<Filesystem>()};
	RUKEN_ASSERT(filesystem, "Cannot import assets without a filesystem");

	std::filesystem::path const& extension  {in_file_path.path.extension()};
	Importer*					 importer   {GetCompatibleImporter(extension)};
	if (!importer)
		throw Exception(std::format("There is no available importer for the '{}' file extension.", extension.generic_string()));

	// --- 2. Import
	ImportContext context {
		.services   = m_service_provider,
		.asset_file = filesystem->Open(in_file_path, EOpenMode::R_Only),
		.resources  = {} // To be filled by the importer
	};

	if (!context.asset_file)
		throw Exception(std::format("Cannot import filed named '{}', because it doesn't exist", in_file_path.ToString()));

	if (auto const* logger {m_service_provider.LocateService<Logger>()})
		logger->Info(service_name, "Importing file named {}", in_file_path.ToString());

	co_await importer->Import(context);

	// --- 3. Writing back to disk
	ParallelForeach(context.resources, [&](ImportContext::ResourceData const in_resource) -> IOTask<RkSize> {
			co_return co_await filesystem->Open (in_resource.path, EOpenMode::RW_CreateAndErase)
										 ->Write(in_resource.data->data(), {}, in_resource.data->size());
	});

	// --- 4. Providing resources to the manager if needed
	if (!in_load_resources)
		co_return;

	ResourceManager* resources  {m_service_provider.LocateService<ResourceManager>()};
	RUKEN_ASSERT    (resources, "Cannot load resources without a resource manager");

	for (auto const& [data, path] : context.resources)
		resources->ProvideResource(path, data);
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

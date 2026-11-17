#include "Filesystem/OS/OSFilesystem.hpp"
#include "Filesystem/OS/OSFile.hpp"
#include "Debug/Logging/Logger.hpp"

USING_RUKEN_NAMESPACE

OSFilesystem::OSFilesystem(
		ServiceProvider& in_service_provider,
		std::filesystem::path const& in_project_path,
		std::filesystem::path const& in_source_modules_path):
	Filesystem           {in_service_provider},
	source_modules_path	 {in_source_modules_path},
	project_path         {in_project_path},
    imported_assets_path {in_project_path / "Imports"}
	// TODO: Returns the windows temporary folder when using WSL, causing an exception to be raised.
	//tmp_path			 {std::filesystem::temp_directory_path()}
{
	if (auto const logger {m_service_provider.LocateService<Logger>()})
		logger->Info(service_name,
				"Opened a standard filesystem. Locations are:"
				"\n\tSource path : {}\n\tProject path : {}\n\tImported assets path : {}",
			std::filesystem::absolute(source_modules_path ).generic_string(),
			std::filesystem::absolute(project_path        ).generic_string(),
			std::filesystem::absolute(imported_assets_path).generic_string()
		);
}

FileHandle OSFilesystem::Open(FilePath const& in_path, EOpenMode const in_open_mode)
{
	std::filesystem::path real_path {(
		GetPathFromLocation(in_path.location) / in_path.path
	).c_str()};

	// Checking for non-existing files
	if ((in_open_mode == EOpenMode:: R_Only ||
		 in_open_mode == EOpenMode::RW_Only) && !exists(real_path))
	{
		if (auto const logger {m_service_provider.LocateService<Logger>()})
			logger->Error(service_name, "Attempted to open non-existent file named {}", real_path.string());

		return nullptr;
	}

	// TODO c++26 enum to string
	if (auto const logger {m_service_provider.LocateService<Logger>()})
		logger->Debug(service_name, "Opening file named {}", real_path.string());

	return std::make_unique<OSFile>(in_path, in_open_mode, real_path);
}

std::filesystem::path OSFilesystem::GetPathFromLocation(EFilesystemLocation const in_location) const noexcept
{
	switch (in_location)
	{
		case EFilesystemLocation::SourceModules:
			return std::filesystem::absolute(source_modules_path);
		case EFilesystemLocation::ProjectDirectory:
			return std::filesystem::absolute(project_path);

		// TODO: Returns the windows temporary folder when using WSL, causing an exception to be raised.
		//case EFilesystemLocation::Temporary:
		//	return std::filesystem::absolute(tmp_path);
		case EFilesystemLocation::ImportedAssets:
			return std::filesystem::absolute(imported_assets_path);

		default:
			std::unreachable();
	}
}
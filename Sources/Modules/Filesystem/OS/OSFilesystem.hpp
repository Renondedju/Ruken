#pragma once

#include "Filesystem/Filesystem.hpp"

BEGIN_RUKEN_NAMESPACE

/**
 * Filesystem implementation of the underlying operating system's filesystem.
 */
struct OSFilesystem final: Filesystem
{
	#pragma region Members

	std::filesystem::path const source_modules_path;
	std::filesystem::path const project_path;
	std::filesystem::path const imported_assets_path;
	//std::filesystem::path const tmp_path;

	#pragma endregion

	#pragma region Lifetime

	/**
	 * Default constructor.
	 * @param in_service_provider Service provider instance.
	 * @param in_project_path The root directory of the project, listed as ELocation::ProjectDirectory.
	 * @param in_source_modules_path Ruken modules path.
	 */
	explicit OSFilesystem(ServiceProvider& in_service_provider,
		std::filesystem::path const& in_project_path,
		std::filesystem::path const& in_source_modules_path);

	OSFilesystem           (OSFilesystem const& in_copy) = delete;
	OSFilesystem           (OSFilesystem&&      in_move) = delete;
	OSFilesystem& operator=(OSFilesystem const& in_copy) = delete;
	OSFilesystem& operator=(OSFilesystem&&      in_move) = delete;
	~OSFilesystem()						      override = default;

	#pragma endregion

	#pragma region Methods

	/**
	 * Opens a file.
	 * @param in_path Path of the file.
	 * @param in_open_mode Open mode.
	 * @return File instance or nullptr.
	 */
	FileHandle Open(FilePath const& in_path, EOpenMode in_open_mode) override;

	/**
	 * Returns a path corresponding to the passed location.
	 * @param in_location Location.
	 * @return Path.
	 */
	std::filesystem::path GetPathFromLocation(EFilesystemLocation in_location) const noexcept;

	#pragma endregion
};

END_RUKEN_NAMESPACE

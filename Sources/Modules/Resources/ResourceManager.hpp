#pragma once

#include "Core/Meta/Meta.hpp"
#include "Core/Service.hpp"

#include "Resources/Assets/AssetImporter.hpp"
#include "Resources/ResourceManifest.hpp"
#include "Resources/ResourceHandle.hpp"
#include "Resources/ResourceLoader.hpp"
#include "Resources/IResourceData.hpp"

#include "Filesystem/IOJobQueue.hpp"
#include "Filesystem/FilePath.hpp"

#include <unordered_map>

BEGIN_RUKEN_NAMESPACE

using ResourceIdentifier = std::size_t;

/**
 * @brief Loads resources from filesystem and roots them to a runtime handle.
 *
 * The resource pipeline starts from an asset file that we need to import.
 * Importing an asset allows us to extract multiple resources from it, as well as
 * applying some kind of pre-processing to optimize the runtime. (Ex.: A .fbx file containing multiple models).
 *
 * This process is usually done ahead of time, although you could make it happen at runtime with proper care.
 * Importers are not required to use a ruken::Filesystem service to read an asset because some might simply not support it.
 * Resulting artifacts are then serialized to the filesystem, ready to be picked up by the runtime.
 *
 * | ----------- AHEAD OF TIME ------------ | ------------ RUNTIME --------------------- |
 * |                                        |                                            |
 *				   / Resource > Save \              / Resource > Load \
 * Asset > Import |> Resource > Save |> Filesystem |> Resource > Load |> Runtime Handle
 *				   \ Resource > Save /              \ ...			  /
 *
 * @note The resource manager only emits a handle but does not contain the actual lifetime logic.
 */
struct ResourceManager final : Service
{
	/// @brief Pretty name of the service.
	constexpr static std::string_view service_name = RUKEN_STRING(ResourceManager);

	#pragma region Lifetime

	explicit ResourceManager(ServiceProvider& in_provider) noexcept;
	ResourceManager(ResourceManager const&)	           = delete;
	ResourceManager(ResourceManager&&)		           = delete;
	ResourceManager& operator=(ResourceManager const&) = delete;
	ResourceManager& operator=(ResourceManager&&)	   = delete;
	~ResourceManager() override					       = default;

	#pragma endregion

	#pragma region Methods

	/// @brief Provides a new importer type to the library.
	template <typename TLoader> requires std::is_base_of_v<ResourceLoader, TLoader>
	RkVoid ProvideLoader() noexcept;

	/// @brief Returns the corresponding resource handle and starts loading it from disk asynchronously if needed.
	template <CResourceData TResource>
	ResourceHandle<TResource> Request(FilePath const& in_file_path);

	/// @brief Provides a new version of a resource.
	template<CResourceData TResource>
	ResourceHandle<TResource> ProvideResource(FilePath const& in_file_path, ResourcePtr<TResource> in_resource);

	/// @brief Provides a new version of a resource from raw bytes.
	///		   This is useful to avoid having to read back from disc when imported data is still in memory.
	RkVoid ProvideResource(FilePath const& in_file_path, ImmutableByteArrayPtr in_data);

	#pragma endregion

	private:

		#pragma region Members

		std::vector		  <std::unique_ptr<ResourceLoader>>      m_loaders         {};
		std::unordered_map<ResourceIdentifier, ResourceManifest> m_manifests 	   {};
		std::mutex												 m_manifests_mutex {};

		#pragma endregion

		#pragma region Methods

		/// @brief Looks though the importers and returns the first compatible one or nullptr if not found.
		ResourceLoader* GetCompatibleLoader(std::filesystem::path const& in_extension) const;

		/// @brief Loads or updates asynchronously the actual contents of a resource into the manager.
		IOTask<RkVoid> AsyncLoad(ResourceManifest* in_manifest, FilePath in_filepath) const noexcept;
		IOTask<RkVoid> AsyncLoad(ResourceManifest* in_manifest, FilePath in_filepath, ImmutableByteArrayPtr in_data) const noexcept;

		#pragma endregion
};


END_RUKEN_NAMESPACE

#include "Resources/ResourceManager.inl"
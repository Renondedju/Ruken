#pragma once

#include "Resources/ImmutableByteArrayPtr.hpp"
#include "Core/ServiceProvider.hpp"
#include "Filesystem/File.hpp"

BEGIN_RUKEN_NAMESPACE

struct ImportContext
{
	struct ResourceData
	{
		ImmutableByteArrayPtr data {};
		FilePath		      path {};
	};

	ServiceProvider const&	  services;
	FileHandle const		  asset_file {};
	std::vector<ResourceData> resources  {};
};

END_RUKEN_NAMESPACE
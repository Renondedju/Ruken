#pragma once

#include "Filesystem/FilePath.hpp"
#include "Core/ServiceProvider.hpp"
#include "Resources/ImmutableByteArrayPtr.hpp"

BEGIN_RUKEN_NAMESPACE

struct LoadContext
{
	ServiceProvider const& services;
	FilePath	    const  file_path {};
	ImmutableByteArrayPtr  data		 {};
};

END_RUKEN_NAMESPACE
#pragma once

#include "Core/Build/Namespace.hpp"

BEGIN_RUKEN_NAMESPACE

enum class EOpenMode
{
	R_Only,               // Read only , file must already exist.
	RW_Only,             //  Read/Write, file must already exist.
	RW_Create,		    //   Read/Write, file will be created if needed.
	RW_CreateAndErase, //    Read/Write, file will be created or erased if it already existed.
};

END_RUKEN_NAMESPACE
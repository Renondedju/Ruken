#include "Filesystem/EFilePosition.hpp"
#include "Filesystem/OS/OSFile.hpp"
#include "Filesystem/OS/OSFilesystem.hpp"

#include <utility>

USING_RUKEN_NAMESPACE

OSFile::OSFile(FilePath const& in_path, EOpenMode const in_open_mode, std::filesystem::path const& in_os_path):
	File {in_path, in_open_mode}
{
	std::string_view mode_string;
	switch (in_open_mode)
	{
		case EOpenMode::R_Only:
			mode_string = "rb";
			break;
		case EOpenMode::RW_Only:
			mode_string = "rb+";
			break;
		case EOpenMode::RW_Create:
			mode_string = "ab";
			break;
		case EOpenMode::RW_CreateAndErase:
			mode_string = "wb+";
			break;

		default:
			std::unreachable();
	}

	auto file_path = in_os_path.generic_string();
	file_handle    = std::fopen(file_path.c_str(), mode_string.data());

	if (!file_handle)
		throw Exception(std::format("Failed to open file named : {}", file_path));
}

OSFile::~OSFile() noexcept
{
	if (file_handle)
		std::fclose(file_handle);
}

IOTask<RkSize> OSFile::Read(RkVoid* in_destination, FileCursor const in_start_position, RkSize const in_size) const
{
	std::fseek(file_handle, static_cast<long>(in_start_position.offset), GetOrigin(in_start_position.position));
	std::size_t bytes_read {std::fread(in_destination, sizeof(RkByte), in_size, file_handle)};

	if (std::ferror(file_handle))
		throw ErrnoException(errno);

	co_return bytes_read;
}

IOTask<RkSize> OSFile::Write(RkVoid const* in_source, FileCursor const in_start_position, RkSize const in_size)
{
	std::fseek(file_handle, static_cast<long>(in_start_position.offset), GetOrigin(in_start_position.position));
	std::size_t bytes_written {std::fwrite(in_source, sizeof(RkByte), in_size, file_handle)};

	if (std::ferror(file_handle))
		throw ErrnoException(errno);

	co_return bytes_written;
}

RkSize OSFile::GetFileSize() const
{
	std::fseek(file_handle, 0, SEEK_END);
	return std::ftell(file_handle);
}

int OSFile::GetOrigin(EFilePosition const in_position) noexcept
{
	switch (in_position)
	{
		case EFilePosition::End:
			return SEEK_END;
		case EFilePosition::Current:
			return SEEK_CUR;
		case EFilePosition::Beginning:
			return SEEK_SET;

		default:
			std::unreachable();
	}
}

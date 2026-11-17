cmake_minimum_required(VERSION 3.28)

# Creating a new service
include(${RUKEN_SOURCES_DIR}/CMake/RkModule.cmake)
register_ruken_module(RkFilesystem)

# Files
target_sources(RkFilesystem PUBLIC
        FILE_SET HEADERS FILES
    Filesystem.hpp
    EFilesystemLocation.hpp
    FilePath.hpp
    IOJobQueue.hpp
    File.hpp
    OS/OSFilesystem.hpp
    OS/OSFile.hpp
    FileCursor.hpp
)

target_sources(RkFilesystem PRIVATE
    OS/OSFilesystem.cpp
    OS/OSFile.cpp
    Filesystem.cpp
)

target_link_libraries(RkFilesystem PUBLIC RkCore)
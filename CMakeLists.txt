cmake_minimum_required(VERSION 3.28)

project(MediCore VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

include(FetchContent)

# Build SFML as static libraries so SFML DLLs do not need to be copied manually
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    SFML
    GIT_REPOSITORY https://github.com/SFML/SFML.git
    GIT_TAG        3.1.0
    GIT_SHALLOW    ON
    EXCLUDE_FROM_ALL
    SYSTEM
)
FetchContent_MakeAvailable(SFML)

# Workaround for GNU windres failing when the project path contains spaces (e.g. "DSA project").
# Both ftver.rc (FreeType) and version.rc (FLAC) are DLL version resources unused in static builds.
if (MINGW AND NOT BUILD_SHARED_LIBS)
    if (TARGET freetype)
        get_target_property(_ft_src_dir freetype SOURCE_DIR)
        if (_ft_src_dir AND EXISTS "${_ft_src_dir}/src/base/ftver.rc")
            set_source_files_properties("${_ft_src_dir}/src/base/ftver.rc"
                TARGET_DIRECTORY freetype
                PROPERTIES HEADER_FILE_ONLY TRUE
            )
        endif ()
    endif ()
    if (TARGET FLAC)
        get_target_property(_flac_src_dir FLAC SOURCE_DIR)
        if (_flac_src_dir AND EXISTS "${_flac_src_dir}/src/libFLAC/version.rc")
            set_source_files_properties("${_flac_src_dir}/src/libFLAC/version.rc"
                TARGET_DIRECTORY FLAC
                PROPERTIES HEADER_FILE_ONLY TRUE
            )
        endif ()
    endif ()
endif ()

add_executable(MediCore
    src/main.cpp
)

target_include_directories(MediCore PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_features(MediCore PRIVATE cxx_std_17)

target_link_libraries(MediCore PRIVATE
    SFML::Graphics
    SFML::Window
    SFML::System
)

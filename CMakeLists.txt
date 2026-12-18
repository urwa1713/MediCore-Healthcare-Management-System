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

set(MEDICORE_CORE_SOURCES
    src/controllers/ScreenManager.cpp
    src/controllers/AppController.cpp
    src/dsa/AVLTree.cpp
    src/dsa/DepartmentGraph.cpp
    src/dsa/HashTable.cpp
    src/dsa/MaxHeap.cpp
    src/managers/PatientManager.cpp
    src/managers/DoctorManager.cpp
    src/managers/AppointmentManager.cpp
    src/managers/EmergencyManager.cpp
    src/persistence/FileManager.cpp
)

set(MEDICORE_GUI_SOURCES
    ${MEDICORE_CORE_SOURCES}
    src/gui/Application.cpp
    src/gui/resources/FontManager.cpp
    src/gui/components/DrawUtils.cpp
    src/gui/components/IconRenderer.cpp
    src/gui/components/Label.cpp
    src/gui/components/Button.cpp
    src/gui/components/Card.cpp
    src/gui/components/StatusBadge.cpp
    src/gui/components/TextInput.cpp
    src/gui/components/Dropdown.cpp
    src/gui/components/Table.cpp
    src/gui/components/Notification.cpp
    src/gui/components/ConfirmDialog.cpp
    src/gui/components/Sidebar.cpp
    src/gui/components/Header.cpp
    src/gui/screens/DashboardScreen.cpp
    src/gui/screens/PatientScreen.cpp
    src/gui/screens/DoctorScreen.cpp
    src/gui/screens/AppointmentScreen.cpp
    src/gui/screens/EmergencyScreen.cpp
    src/gui/screens/RoutingScreen.cpp
    src/gui/screens/DsaMonitorScreen.cpp
    src/gui/screens/ReportsScreen.cpp
    src/gui/screens/DataScreen.cpp
)

add_executable(MediCore
    src/main.cpp
    ${MEDICORE_GUI_SOURCES}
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

# Copy local assets (bundled Lato fonts) next to the runtime executable
add_custom_command(TARGET MediCore POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:MediCore>/assets"
)

add_executable(MediCoreGuiTests
    tests/gui_components_test.cpp
    ${MEDICORE_GUI_SOURCES}
)

target_include_directories(MediCoreGuiTests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_features(MediCoreGuiTests PRIVATE cxx_std_17)

target_link_libraries(MediCoreGuiTests PRIVATE
    SFML::Graphics
    SFML::Window
    SFML::System
)

add_custom_command(TARGET MediCoreGuiTests POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:MediCoreGuiTests>/assets"
)

add_executable(MediCoreAppointmentTests
    tests/appointment_queue_test.cpp
    ${MEDICORE_CORE_SOURCES}
)

target_include_directories(MediCoreAppointmentTests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_features(MediCoreAppointmentTests PRIVATE cxx_std_17)

include(CTest)
if (BUILD_TESTING)
    # These suites use assertions for their checks, including in Release builds.
    foreach (test_target IN ITEMS MediCoreGuiTests MediCoreAppointmentTests)
        if (MSVC)
            target_compile_options(${test_target} PRIVATE /UNDEBUG)
        else ()
            target_compile_options(${test_target} PRIVATE -UNDEBUG)
        endif ()
    endforeach ()
    file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/core-test-run")
    add_test(NAME MediCore.Core COMMAND MediCoreAppointmentTests
        WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/core-test-run")
    add_test(NAME MediCore.GUI COMMAND MediCoreGuiTests
        WORKING_DIRECTORY "$<TARGET_FILE_DIR:MediCoreGuiTests>")
endif ()

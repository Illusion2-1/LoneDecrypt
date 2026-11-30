cmake_minimum_required(VERSION 3.25)

file(READ "${CMAKE_CURRENT_SOURCE_DIR}/VERSION" LONEDECRYPT_VERSION)
string(STRIP "${LONEDECRYPT_VERSION}" LONEDECRYPT_VERSION)
if(NOT LONEDECRYPT_VERSION MATCHES "^(0|[1-9][0-9]*)\\.(0|[1-9][0-9]*)\\.(0|[1-9][0-9]*)$")
    message(FATAL_ERROR "VERSION must contain a version in MAJOR.MINOR.PATCH format")
endif()
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/VERSION")
project(LoneDecrypt VERSION "${LONEDECRYPT_VERSION}" LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(CTest)
option(LONEDECRYPT_BUILD_APP "Build the Qt application" ON)

add_library(lonedecrypt_core STATIC
    src/core/calendar_model.cpp
    src/core/calendar_predictor.cpp
    src/core/expiry_predictor.cpp
    src/core/bundled_data.cpp
    src/core/bundled_expiries.cpp
)
add_library(LoneDecrypt::Core ALIAS lonedecrypt_core)
target_include_directories(lonedecrypt_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_features(lonedecrypt_core PUBLIC cxx_std_23)
set_target_properties(lonedecrypt_core PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_compile_options(lonedecrypt_core PRIVATE
    "$<$<CXX_COMPILER_ID:MSVC>:/W4;/permissive-;/Zc:__cplusplus;/utf-8>"
    "$<$<CXX_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic>"
)

if(BUILD_TESTING AND NOT ANDROID AND NOT CMAKE_CROSSCOMPILING)
    add_subdirectory(tests)
endif()

if(NOT LONEDECRYPT_BUILD_APP)
    return()
endif()

option(LONEDECRYPT_DEPLOY_RUNTIME "Deploy Qt libraries, plugins and QML imports" ${WIN32})
if(WIN32 AND LONEDECRYPT_DEPLOY_RUNTIME AND NOT DEFINED CMAKE_INSTALL_BINDIR)
    # Install the portable EXE and its runtime DLLs together at the ZIP root.
    set(CMAKE_INSTALL_BINDIR ".")
endif()
if(LONEDECRYPT_DEPLOY_RUNTIME AND CMAKE_SYSTEM_NAME STREQUAL "Linux")
    # Distribution Qt plugins may not have an RPATH entry to resize.
    set(QT_DEPLOY_USE_PATCHELF ON)
endif()

find_package(Qt6 6.11.2 EXACT REQUIRED COMPONENTS Quick QuickControls2)
qt_standard_project_setup(REQUIRES 6.11)
set(QT_QML_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/qml")

qt_add_executable(LoneDecrypt
    src/main.cpp
)

set_source_files_properties(qml/TerminalTheme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
set(lonedecrypt_qml_files
    qml/Main.qml
    qml/TerminalTheme.qml
    qml/TerminalText.qml
    qml/Bootstrap.qml
    qml/UiText.qml
    qml/TerminalRow.qml
    qml/TerminalButton.qml
    qml/TerminalReadout.qml
    qml/TerminalField.qml
    qml/CodePanel.qml
    qml/TerminalWorkspace.qml
)
foreach(qml_file IN LISTS lonedecrypt_qml_files)
    get_filename_component(qml_name "${qml_file}" NAME)
    set_source_files_properties("${qml_file}" PROPERTIES QT_RESOURCE_ALIAS "${qml_name}")
endforeach()
qt_add_qml_module(LoneDecrypt
    URI LoneDecrypt
    VERSION 1.0
    QML_FILES ${lonedecrypt_qml_files}
    SOURCES src/app_controller.hpp src/app_controller.cpp
)
# Qt adds the source root for generated QML includes, but our headers live in src.
# On Windows, the root's VERSION file would shadow the standard <version> header.
get_target_property(lonedecrypt_include_dirs LoneDecrypt INCLUDE_DIRECTORIES)
list(REMOVE_ITEM lonedecrypt_include_dirs "${CMAKE_CURRENT_SOURCE_DIR}")
set_property(TARGET LoneDecrypt PROPERTY INCLUDE_DIRECTORIES "${lonedecrypt_include_dirs}")
target_include_directories(LoneDecrypt PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
qt_add_resources(LoneDecrypt terminal_fonts
    PREFIX /fonts
    BASE assets/fonts
    FILES assets/fonts/LiberationMono-Regular.ttf assets/fonts/OFL.txt
)
qt_add_resources(LoneDecrypt app_licenses
    PREFIX /licenses
    BASE "${CMAKE_CURRENT_SOURCE_DIR}"
    FILES
        LICENSE
        THIRD_PARTY_NOTICES.md
        LICENSES/LGPL-3.0-only.txt
        LICENSES/GPL-3.0-only.txt
        LICENSES/Apache-2.0-WITH-LLVM-exception.txt
)

target_link_libraries(LoneDecrypt PRIVATE Qt6::Quick LoneDecrypt::Core)
target_compile_definitions(LoneDecrypt PRIVATE
    LONEDECRYPT_VERSION="${PROJECT_VERSION}"
)
target_compile_options(LoneDecrypt PRIVATE
    "$<$<CXX_COMPILER_ID:MSVC>:/W4;/permissive-;/Zc:__cplusplus;/utf-8>"
    "$<$<CXX_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic>"
)

set_target_properties(LoneDecrypt PROPERTIES WIN32_EXECUTABLE TRUE)

# The offline UI uses neither network discovery/TLS nor QML debugging.
set(unused_release_plugin_types qmltooling networkinformation tls)

if(ANDROID)
    # Keep Android upgrades ordered by the same version used for release tags.
    if(PROJECT_VERSION_MAJOR GREATER 2099 OR PROJECT_VERSION_MINOR GREATER 999 OR PROJECT_VERSION_PATCH GREATER 999)
        message(FATAL_ERROR "Android versions require MAJOR <= 2099 and MINOR/PATCH <= 999")
    endif()
    math(EXPR LONEDECRYPT_ANDROID_VERSION_CODE
        "${PROJECT_VERSION_MAJOR} * 1000000 + ${PROJECT_VERSION_MINOR} * 1000 + ${PROJECT_VERSION_PATCH}")
    if(LONEDECRYPT_ANDROID_VERSION_CODE LESS 1)
        message(FATAL_ERROR "Android versionCode must be positive")
    endif()
    set(LONEDECRYPT_ANDROID_PACKAGE_NAME "org.lonedecrypt.app" CACHE STRING "Android application ID")
    option(LONEDECRYPT_COMPRESS_ANDROID_LIBS "Compress APK native libraries for download" OFF)
    if(CMAKE_BUILD_TYPE STREQUAL "Release")
        qt_import_plugins(LoneDecrypt EXCLUDE_BY_TYPE ${unused_release_plugin_types})
    endif()
    set_target_properties(LoneDecrypt PROPERTIES
        QT_ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android"
        # Compress native libraries in the distributed APK. Android extracts them at install time.
        QT_ANDROID_LEGACY_PACKAGING "${LONEDECRYPT_COMPRESS_ANDROID_LIBS}"
        QT_ANDROID_PACKAGE_NAME "${LONEDECRYPT_ANDROID_PACKAGE_NAME}"
        QT_ANDROID_APP_NAME LoneDecrypt
        QT_ANDROID_VERSION_NAME "${PROJECT_VERSION}"
        QT_ANDROID_VERSION_CODE "${LONEDECRYPT_ANDROID_VERSION_CODE}"
        QT_ANDROID_MIN_SDK_VERSION 28
        QT_ANDROID_TARGET_SDK_VERSION 36
        QT_ANDROID_COMPILE_SDK_VERSION 36
        QT_ANDROID_SDK_BUILD_TOOLS_REVISION 36.0.0
    )
elseif(NOT CMAKE_CROSSCOMPILING)
    add_custom_target(run
        COMMAND $<TARGET_FILE:LoneDecrypt>
        DEPENDS LoneDecrypt
        USES_TERMINAL
        VERBATIM
    )
endif()

if(BUILD_TESTING AND NOT ANDROID AND NOT CMAKE_CROSSCOMPILING)
    add_executable(app_tests tests/app_controller_tests.cpp src/app_controller.cpp src/app_controller.hpp)
    target_include_directories(app_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
    target_link_libraries(app_tests PRIVATE Qt6::Quick LoneDecrypt::Core)
    add_test(NAME app.controller COMMAND app_tests)
    set_tests_properties(app.controller PROPERTIES
        TIMEOUT 30
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;TZ=America/New_York"
    )
    add_test(NAME app.startup COMMAND LoneDecrypt --smoke-test)
    set_tests_properties(app.startup PROPERTIES
        TIMEOUT 20
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software"
    )
endif()

if(NOT ANDROID)
    install(TARGETS LoneDecrypt
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    )
    install(FILES
        LICENSE
        THIRD_PARTY_NOTICES.md
        LICENSES/LGPL-3.0-only.txt
        LICENSES/GPL-3.0-only.txt
        DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/LoneDecrypt
    )
    install(FILES assets/fonts/OFL.txt
        DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/LoneDecrypt
        RENAME LiberationMono-OFL.txt
    )

    if(LONEDECRYPT_DEPLOY_RUNTIME)
        if(CMAKE_BUILD_TYPE STREQUAL "Release" AND (WIN32 OR CMAKE_SYSTEM_NAME STREQUAL "Linux"))
            # UiText.qml supplies the application's English and Chinese strings.
            set(deploy_options NO_TRANSLATIONS EXCLUDE_PLUGIN_TYPES ${unused_release_plugin_types})
        endif()
        # The portable MSVC release ships the CRT beside the EXE.
        if(MSVC AND CMAKE_BUILD_TYPE STREQUAL "Release")
            set(CMAKE_INSTALL_SYSTEM_RUNTIME_DESTINATION "${CMAKE_INSTALL_BINDIR}")
            include(InstallRequiredSystemLibraries)
            if(NOT CMAKE_INSTALL_SYSTEM_RUNTIME_LIBS)
                message(FATAL_ERROR "MSVC release deployment requires the redistributable runtime DLLs")
            endif()
            # Windows 10/11 provide D3DCompiler_47. This UI has no Shader Model 6 shaders requiring DXC.
            list(APPEND deploy_options NO_COMPILER_RUNTIME
                DEPLOY_TOOL_OPTIONS --no-system-d3d-compiler --no-system-dxc-compiler)
        endif()
        qt_generate_deploy_qml_app_script(
            TARGET LoneDecrypt
            OUTPUT_SCRIPT deploy_script
            ${deploy_options}
        )
        install(SCRIPT ${deploy_script})
    endif()
endif()

# Installers made with CPack (`cpack` in the build folder, after a Release build):
#   Windows: NSIS installer and a portable ZIP   (s3-file-manager-<version>-windows-x64.*)
#   macOS:   disk image with the app bundle      (s3-file-manager-<version>-macos-<arch>.dmg)
# Linux packages are built outside CMake: packaging/ and .github/workflows/release.yml.
# `cmake --install` runs windeployqt / macdeployqt (src/CMakeLists.txt), so the packages
# hold Qt and every other library the app needs.

if(NOT (WIN32 OR APPLE))
    return()
endif()

if(WIN32)
    # MSVC runtime DLLs next to s3fm.exe: no separate VC++ redistributable to install.
    set(CMAKE_INSTALL_SYSTEM_RUNTIME_DESTINATION ${CMAKE_INSTALL_BINDIR})
    include(InstallRequiredSystemLibraries)
endif()
install(FILES "${PROJECT_SOURCE_DIR}/LICENSE" DESTINATION
    $<IF:$<BOOL:${APPLE}>,.,${CMAKE_INSTALL_DATADIR}/doc/s3-file-manager>)

set(CPACK_PACKAGE_NAME "S3 File Manager")
set(CPACK_PACKAGE_VENDOR "Huy Cuong Nguyen")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "${PROJECT_DESCRIPTION}")
set(CPACK_PACKAGE_HOMEPAGE_URL "${PROJECT_HOMEPAGE_URL}")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_INSTALL_DIRECTORY "S3 File Manager")
set(CPACK_PACKAGE_EXECUTABLES s3fm "S3 File Manager")
set(CPACK_STRIP_FILES ON)

if(WIN32)
    set(CPACK_GENERATOR NSIS ZIP)
    set(CPACK_PACKAGE_FILE_NAME "s3-file-manager-${PROJECT_VERSION}-windows-x64")
    set(CPACK_RESOURCE_FILE_LICENSE "${PROJECT_SOURCE_DIR}/LICENSE")
    # The installer and its registry key stay the same across versions, so an update
    # installs over the previous version (after running its uninstaller).
    set(CPACK_PACKAGE_INSTALL_REGISTRY_KEY "S3 File Manager")
    set(CPACK_NSIS_PACKAGE_NAME "S3 File Manager")
    set(CPACK_NSIS_DISPLAY_NAME "S3 File Manager")
    set(CPACK_NSIS_INSTALL_ROOT "$PROGRAMFILES64")
    set(CPACK_NSIS_ENABLE_UNINSTALL_BEFORE_INSTALL ON)
    set(CPACK_NSIS_MANIFEST_DPI_AWARE ON)
    set(CPACK_NSIS_EXECUTABLES_DIRECTORY ${CMAKE_INSTALL_BINDIR})
    set(CPACK_NSIS_INSTALLED_ICON_NAME "${CMAKE_INSTALL_BINDIR}\\\\s3fm.exe")
    set(CPACK_NSIS_MUI_ICON "${PROJECT_SOURCE_DIR}/resources/icons/app.ico")
    set(CPACK_NSIS_MUI_UNIICON "${PROJECT_SOURCE_DIR}/resources/icons/app.ico")
    set(CPACK_NSIS_MUI_FINISHPAGE_RUN s3fm.exe)
    set(CPACK_NSIS_URL_INFO_ABOUT "${PROJECT_HOMEPAGE_URL}")
    set(CPACK_NSIS_HELP_LINK "${PROJECT_HOMEPAGE_URL}")
    set(CPACK_NSIS_CONTACT "${PROJECT_HOMEPAGE_URL}/issues")
    set(CPACK_NSIS_BRANDING_TEXT " ")
    # The portable ZIP opens to one folder named like the file.
    set(CPACK_ARCHIVE_COMPONENT_INSTALL OFF)
    set(CPACK_INCLUDE_TOPLEVEL_DIRECTORY ON)
elseif(APPLE)
    set(CPACK_GENERATOR DragNDrop)
    if(CMAKE_OSX_ARCHITECTURES)
        string(REPLACE ";" "-" S3FM_MAC_ARCH "${CMAKE_OSX_ARCHITECTURES}")
    else()
        set(S3FM_MAC_ARCH ${CMAKE_SYSTEM_PROCESSOR})
    endif()
    set(CPACK_PACKAGE_FILE_NAME "s3-file-manager-${PROJECT_VERSION}-macos-${S3FM_MAC_ARCH}")
    set(CPACK_DMG_VOLUME_NAME "S3 File Manager")
    set(CPACK_DMG_FORMAT UDBZ)
endif()

include(CPack)

cmake_minimum_required (VERSION 3.20)
project (ayatana-appindicator VERSION 2026.11.22 LANGUAGES C)

if (CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
    SET (CMAKE_INSTALL_PREFIX "/usr" CACHE PATH "..." FORCE)
endif (CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)

add_compile_options (-Wall)

if (NOT CMAKE_BUILD_TYPE)
    set (CMAKE_BUILD_TYPE "Release")
elseif (CMAKE_BUILD_TYPE STREQUAL "Debug")
    add_compile_options (-Wextra -Wpedantic -Werror)
endif ()

include (GNUInstallDirs)
find_package (PkgConfig REQUIRED)
pkg_check_modules (PROJECT_LIB REQUIRED IMPORTED_TARGET GLOBAL glib-2.0 gtk+-3.0 ayatana-indicator3-0.4 libayatana-ido3-0.4)
pkg_check_modules (PROJECT_BIN REQUIRED IMPORTED_TARGET GLOBAL glib-2.0 gtk+-3.0 ayatana-indicator3-0.4 ayatana-appindicator-glib )
add_subdirectory (src)
add_subdirectory (data)

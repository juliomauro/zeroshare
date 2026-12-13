# SPDX-License-Identifier: MIT
# Install layout and Debian packaging for the CardputerZero store.
#
# Conformance notes (CardputerZero/packages validator):
#   - executable at usr/bin/<pkg>                       (allowed install root)
#   - launcher entry at usr/share/APPLaunch/applications/*.desktop   (required)
#   - shared files start with the package name          (usr/share/APPLaunch/share/images/zeroshare*.png,
#                                                        usr/lib/zeroshare/filebrowser)
#   - architecture arm64, non-template Maintainer
#   - no systemd service: ZeroShare runs on-demand as the logged-in user,
#     launched by APPLaunch, and starts/stops the web server itself.

include(GNUInstallDirs)

set(APP_DISPLAY_NAME "ZeroShare" CACHE STRING "Human-readable application name")
set(APP_DEBIAN_REVISION "rev1" CACHE STRING "Debian package revision/vendor suffix")
set(APP_DEBIAN_ARCHITECTURE "arm64" CACHE STRING "Debian package architecture")
# The store rejects packages whose Maintainer is still a template/M5Stack
# identity, so this is a real contact.
set(APP_MAINTAINER "Oruam Oliuj <oruamoliuj@gmail.com>" CACHE STRING "Debian package maintainer")
set(APP_PACKAGE_DESCRIPTION "ZeroShare local network file share for CardputerZero"
    CACHE STRING "Debian package summary")

set(APP_GENERATED_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated/package")
configure_file(
  "${CMAKE_CURRENT_LIST_DIR}/templates/app.desktop.in"
  "${APP_GENERATED_DIR}/${PROJECT_NAME}.desktop"
  @ONLY)
configure_file(
  "${CMAKE_CURRENT_LIST_DIR}/templates/conffiles.in"
  "${APP_GENERATED_DIR}/conffiles"
  @ONLY)

# Main executable -> /usr/bin/zeroshare
install(TARGETS ${PROJECT_NAME}
  RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

# Bundled web server -> /usr/lib/zeroshare/filebrowser (package-name-prefixed dir)
install(PROGRAMS "${ZS_FB_BINARY}"
  DESTINATION "lib/${PROJECT_NAME}")

# System configuration -> /etc/zeroshare.conf (a conffile)
install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/config/zeroshare.conf"
  DESTINATION "/etc")

# Launcher icons -> /usr/share/APPLaunch/share/images/zeroshare*.png
install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/assets/images/"
  DESTINATION "${CMAKE_INSTALL_DATADIR}/APPLaunch/share/images"
  FILES_MATCHING PATTERN "zeroshare*.png")

# Launcher entry -> /usr/share/APPLaunch/applications/zeroshare.desktop
install(FILES "${APP_GENERATED_DIR}/${PROJECT_NAME}.desktop"
  DESTINATION "${CMAKE_INSTALL_DATADIR}/APPLaunch/applications")

install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/README.md"
  DESTINATION "${CMAKE_INSTALL_DOCDIR}")
install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE"
  DESTINATION "${CMAKE_INSTALL_DOCDIR}")
install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/third_party/filebrowser/LICENSE.filebrowser"
  DESTINATION "${CMAKE_INSTALL_DOCDIR}"
  OPTIONAL)

set(CPACK_GENERATOR "DEB")
set(CPACK_PACKAGING_INSTALL_PREFIX "/usr")
set(CPACK_OUTPUT_FILE_PREFIX "${CMAKE_CURRENT_SOURCE_DIR}/dist")
set(CPACK_PACKAGE_NAME "${APP_DISPLAY_NAME}")
set(CPACK_PACKAGE_VENDOR "${APP_MAINTAINER}")
set(CPACK_PACKAGE_CONTACT "${APP_MAINTAINER}")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "${APP_PACKAGE_DESCRIPTION}")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_FILE_NAME "${APP_DISPLAY_NAME}_${PROJECT_VERSION}_${APP_DEBIAN_REVISION}_${APP_DEBIAN_ARCHITECTURE}")
set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE")

string(TOLOWER "${APP_DISPLAY_NAME}" APP_DEBIAN_PACKAGE_NAME)
string(REGEX REPLACE "[^a-z0-9+.-]" "-" APP_DEBIAN_PACKAGE_NAME "${APP_DEBIAN_PACKAGE_NAME}")
set(CPACK_DEBIAN_PACKAGE_NAME "${APP_DEBIAN_PACKAGE_NAME}")
set(CPACK_DEBIAN_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_DEBIAN_PACKAGE_RELEASE "${APP_DEBIAN_REVISION}")
set(CPACK_DEBIAN_PACKAGE_ARCHITECTURE "${APP_DEBIAN_ARCHITECTURE}")
set(CPACK_DEBIAN_PACKAGE_MAINTAINER "${APP_MAINTAINER}")
set(CPACK_DEBIAN_PACKAGE_SECTION "utils")
set(CPACK_DEBIAN_PACKAGE_PRIORITY "optional")
# The app is a small fbdev client; the server is a static Go binary. Only libc
# and the C++ runtime are needed.
set(CPACK_DEBIAN_PACKAGE_DEPENDS "libc6, libstdc++6, libgcc-s1")
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS OFF)
set(CPACK_DEBIAN_PACKAGE_CONTROL_STRICT_PERMISSION TRUE)
set(CPACK_DEBIAN_PACKAGE_CONTROL_EXTRA "${APP_GENERATED_DIR}/conffiles")

include(CPack)

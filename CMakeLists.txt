cmake_minimum_required(VERSION 3.16)
project(Ronto VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
if(MSVC)
  add_compile_options(/utf-8)
endif()

find_package(Qt6 REQUIRED COMPONENTS Widgets Concurrent Network)

set(SOURCES
  src/main.cpp src/mainwindow.cpp src/mainwindow.h
  src/converter.cpp src/converter.h src/i18n.cpp src/i18n.h
  resources/resources.qrc)
if(WIN32)
  list(APPEND SOURCES packaging/windows/ronto.rc)
endif()

add_executable(ronto ${SOURCES})
target_link_libraries(ronto PRIVATE Qt6::Widgets Qt6::Concurrent Qt6::Network)
set_target_properties(ronto PROPERTIES WIN32_EXECUTABLE ON)

# ---------- Linux: install rules and DEB/RPM packages ----------
if(UNIX AND NOT APPLE)
  install(TARGETS ronto RUNTIME DESTINATION bin)
  install(FILES packaging/linux/ronto.desktop DESTINATION share/applications)
  set(ICON_SIZES 16 32 48 64 128 256 512)
  foreach(S ${ICON_SIZES})
    install(FILES resources/icons/${S}x${S}.png
            DESTINATION share/icons/hicolor/${S}x${S}/apps RENAME ronto.png)
  endforeach()
  install(FILES resources/icons/128x128.png DESTINATION share/pixmaps RENAME ronto.png)
  install(FILES resources/icon.svg DESTINATION share/icons/hicolor/scalable/apps RENAME ronto.svg)

  # Right-click entries for file managers
  install(FILES packaging/linux/ronto-servicemenu.desktop DESTINATION share/kio/servicemenus RENAME ronto.desktop)
  install(FILES packaging/linux/ronto.nemo_action DESTINATION share/nemo/actions)
  install(FILES packaging/linux/ronto-filemanager-action.desktop DESTINATION share/file-manager/actions RENAME ronto.desktop)

  set(CPACK_PACKAGE_NAME "ronto")
  set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
  set(CPACK_PACKAGE_CONTACT "Ronto <ronto@example.com>")
  set(CPACK_PACKAGE_VENDOR "Ronto")
  set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Drop-in image downgrader")
  set(CPACK_PACKAGING_INSTALL_PREFIX "/usr")
  set(CPACK_GENERATOR "DEB;RPM")

  set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
  set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
  set(CPACK_DEBIAN_PACKAGE_SECTION "graphics")
  set(CPACK_DEBIAN_PACKAGE_RECOMMENDS "qt6-image-formats-plugins, libqt6svg6")
  set(CPACK_DEBIAN_PACKAGE_CONTROL_EXTRA "${CMAKE_SOURCE_DIR}/packaging/linux/postinst")

  set(CPACK_RPM_FILE_NAME RPM-DEFAULT)
  set(CPACK_RPM_PACKAGE_LICENSE "MIT")
  set(CPACK_RPM_PACKAGE_GROUP "Applications/Multimedia")
  set(CPACK_RPM_PACKAGE_AUTOREQ OFF)
  set(CPACK_RPM_PACKAGE_REQUIRES "qt6-qtbase-gui, qt6-qtimageformats")
  set(CPACK_RPM_POST_INSTALL_SCRIPT_FILE "${CMAKE_SOURCE_DIR}/packaging/linux/postinst.sh")
  set(CPACK_RPM_POST_UNINSTALL_SCRIPT_FILE "${CMAKE_SOURCE_DIR}/packaging/linux/postinst.sh")
  # Directories owned by other packages must not be listed in our RPM (avoids file conflicts)
  set(_excl /usr/share/applications /usr/share/pixmaps /usr/share/icons /usr/share/icons/hicolor
            /usr/share/icons/hicolor/scalable /usr/share/icons/hicolor/scalable/apps
            /usr/share/kio /usr/share/kio/servicemenus /usr/share/nemo /usr/share/nemo/actions
            /usr/share/file-manager /usr/share/file-manager/actions)
  foreach(S ${ICON_SIZES})
    list(APPEND _excl /usr/share/icons/hicolor/${S}x${S} /usr/share/icons/hicolor/${S}x${S}/apps)
  endforeach()
  set(CPACK_RPM_EXCLUDE_FROM_AUTO_FILELIST_ADDITION ${_excl})
  include(CPack)
endif()

cmake_minimum_required(VERSION 3.25)
project(proton_drive_aaha_qt VERSION 3.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

include(CTest)
include(GNUInstallDirs)
find_package(Qt6 6.11 REQUIRED COMPONENTS Core DBus Network PrintSupport Test Widgets WebEngineCore WebEngineWidgets)

set(AAHA_EDITION "preview" CACHE STRING "Qt package edition: preview or production")
set_property(CACHE AAHA_EDITION PROPERTY STRINGS preview production)
if(AAHA_EDITION STREQUAL "production")
  set(AAHA_APP_NAME proton-drive-aaha)
  set(AAHA_APP_ICON assets/qt/aaha-drive-folder.svg)
  set(AAHA_DESKTOP_FILE packaging/fedora/proton-drive-aaha.desktop)
elseif(AAHA_EDITION STREQUAL "preview")
  set(AAHA_APP_NAME proton-drive-aaha-qt-preview)
  set(AAHA_APP_ICON assets/qt/aaha-drive.svg)
  set(AAHA_DESKTOP_FILE packaging/fedora/proton-drive-aaha-qt-preview.desktop)
else()
  message(FATAL_ERROR "AAHA_EDITION must be preview or production")
endif()

add_library(proton_drive_qt_core STATIC
  src-qt/app_identity.cpp src-qt/app_identity.h
  src-qt/navigation_policy.cpp
  src-qt/browser_session.cpp src-qt/browser_session.h
  src-qt/single_instance.cpp src-qt/single_instance.h
  src-qt/drive_page.cpp src-qt/drive_page.h
  src-qt/drive_window.cpp src-qt/drive_window.h
  src-qt/download_manager.cpp src-qt/download_manager.h
  src-qt/desktop_integration.cpp src-qt/desktop_integration.h
)
target_include_directories(proton_drive_qt_core PUBLIC src-qt)
target_link_libraries(proton_drive_qt_core PUBLIC
  Qt6::Core Qt6::DBus Qt6::Network Qt6::PrintSupport Qt6::Widgets Qt6::WebEngineCore Qt6::WebEngineWidgets)

add_executable(${AAHA_APP_NAME} src-qt/main.cpp)
target_link_libraries(${AAHA_APP_NAME} PRIVATE proton_drive_qt_core)
if(AAHA_EDITION STREQUAL "production")
  target_compile_definitions(${AAHA_APP_NAME} PRIVATE AAHA_PRODUCTION=1)
endif()
install(TARGETS ${AAHA_APP_NAME} RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES ${AAHA_DESKTOP_FILE}
        DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/applications)
install(FILES ${AAHA_APP_ICON}
        DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/icons/hicolor/scalable/apps
        RENAME ${AAHA_APP_NAME}.svg)
set(AAHA_DOCDIR ${CMAKE_INSTALL_DATAROOTDIR}/doc/${AAHA_APP_NAME})
install(FILES docs/testing/fedora-qt-production.md
        DESTINATION ${AAHA_DOCDIR}/docs/testing)
if(AAHA_EDITION STREQUAL "preview")
  install(FILES docs/testing/fedora-qt-preview.md
          DESTINATION ${AAHA_DOCDIR}/docs/testing)
endif()
install(FILES
        docs/research/2026-12-08-fedora-qtwebengine-google-boundary.md
        docs/research/2026-12-08-proton-drive-qt-provider-rights.md
        DESTINATION ${AAHA_DOCDIR}/docs/research)

if(BUILD_TESTING)
  add_executable(test_app_identity tests/qt/test_app_identity.cpp)
  target_link_libraries(test_app_identity PRIVATE proton_drive_qt_core Qt6::Test)
  add_test(NAME app_identity COMMAND test_app_identity)

  add_executable(test_navigation_policy tests/qt/test_navigation_policy.cpp)
  target_link_libraries(test_navigation_policy PRIVATE proton_drive_qt_core Qt6::Test)
  add_test(NAME navigation_policy COMMAND test_navigation_policy)

  add_executable(test_browser_session tests/qt/test_browser_session.cpp)
  target_link_libraries(test_browser_session PRIVATE proton_drive_qt_core Qt6::Test)
  add_test(NAME browser_session COMMAND test_browser_session)
  set_tests_properties(browser_session PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

  add_executable(test_single_instance tests/qt/test_single_instance.cpp)
  target_link_libraries(test_single_instance PRIVATE proton_drive_qt_core Qt6::Test)
  add_executable(single_instance_probe tests/qt/single_instance_probe.cpp)
  target_link_libraries(single_instance_probe PRIVATE proton_drive_qt_core)
  add_dependencies(test_single_instance single_instance_probe)
  add_test(NAME single_instance COMMAND test_single_instance)

  add_executable(test_drive_window tests/qt/test_drive_window.cpp)
  target_link_libraries(test_drive_window PRIVATE proton_drive_qt_core Qt6::Test)
  add_test(NAME drive_window COMMAND test_drive_window)
  set_tests_properties(drive_window PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

  add_executable(test_folder_upload tests/qt/test_folder_upload.cpp)
  target_link_libraries(test_folder_upload PRIVATE proton_drive_qt_core Qt6::Test)
  add_test(NAME folder_upload COMMAND test_folder_upload)
  set_tests_properties(folder_upload PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QTWEBENGINE_CHROMIUM_FLAGS=--disable-gpu" TIMEOUT 60)

  add_executable(test_frame_pdf_export tests/qt/test_frame_pdf_export.cpp)
  target_link_libraries(test_frame_pdf_export PRIVATE proton_drive_qt_core Qt6::Test)
  add_test(NAME frame_pdf_export COMMAND test_frame_pdf_export)
  set_tests_properties(frame_pdf_export PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

  add_executable(test_download_manager tests/qt/test_download_manager.cpp)
  target_link_libraries(test_download_manager PRIVATE proton_drive_qt_core Qt6::Test)
  add_test(NAME download_manager COMMAND test_download_manager)
  set_tests_properties(download_manager PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

  add_executable(test_launch_arguments tests/qt/test_launch_arguments.cpp)
  target_link_libraries(test_launch_arguments PRIVATE Qt6::Core Qt6::Test)
  add_dependencies(test_launch_arguments ${AAHA_APP_NAME})
  add_test(NAME launch_arguments COMMAND test_launch_arguments)
  set_tests_properties(launch_arguments PROPERTIES
    ENVIRONMENT "AAHA_TEST_APP=$<TARGET_FILE:${AAHA_APP_NAME}>")
endif()

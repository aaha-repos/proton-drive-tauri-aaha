cmake_minimum_required(VERSION 3.25)
project(proton_drive_aaha_qt VERSION 3.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

include(CTest)
find_package(Qt6 6.11 REQUIRED COMPONENTS Core Test Widgets WebEngineCore)

if(BUILD_TESTING)
  add_executable(test_navigation_policy tests/qt/test_navigation_policy.cpp src-qt/navigation_policy.cpp)
  target_include_directories(test_navigation_policy PRIVATE src-qt)
  target_link_libraries(test_navigation_policy PRIVATE Qt6::Core Qt6::Test)
  add_test(NAME navigation_policy COMMAND test_navigation_policy)

  add_executable(test_browser_session tests/qt/test_browser_session.cpp src-qt/browser_session.cpp src-qt/browser_session.h)
  target_include_directories(test_browser_session PRIVATE src-qt)
  target_link_libraries(test_browser_session PRIVATE Qt6::Core Qt6::Test Qt6::Widgets Qt6::WebEngineCore)
  add_test(NAME browser_session COMMAND test_browser_session)
  set_tests_properties(browser_session PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()

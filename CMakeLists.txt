cmake_minimum_required(VERSION 3.24)

if(NOT DEFINED ANKH_VERSION)
  message(FATAL_ERROR "ANKH_VERSION is required, for example 2026.11.07.1530")
endif()
if(NOT DEFINED ANKH_INNO_VERSION)
  message(FATAL_ERROR "ANKH_INNO_VERSION is required, for example 6.7.3")
endif()
if(NOT ANKH_VERSION MATCHES "^([0-9][0-9][0-9][0-9])\\.([0-9][0-9])\\.([0-9][0-9])\\.([0-9][0-9][0-9][0-9])$")
  message(FATAL_ERROR "ANKH_VERSION must be YYYY.MM.DD.HHMM, got ${ANKH_VERSION}")
endif()
set(ankhVersionParts "${CMAKE_MATCH_1}" "${CMAKE_MATCH_2}" "${CMAKE_MATCH_3}" "${CMAKE_MATCH_4}")
set(partIndex 1)
foreach(part IN LISTS ankhVersionParts)
  string(REGEX REPLACE "^0+([0-9])" "\\1" ANKH_V${partIndex} "${part}")
  math(EXPR partIndex "${partIndex} + 1")
endforeach()

project(ankh VERSION ${ANKH_V1}.${ANKH_V2}.${ANKH_V3}.${ANKH_V4} LANGUAGES CXX RC)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Svg SvgWidgets Network Xml Test)
qt_standard_project_setup()

configure_file(src/appVersion.h.in appVersion.h @ONLY)
configure_file(src/thirdParty.json.in thirdParty.json @ONLY)
configure_file(src/ankh.rc.in ankh.rc @ONLY)

qt_add_executable(ankh WIN32
  src/main.cpp
  src/fatal.cpp
  src/cleanStart.cpp
  src/calendarVersion.cpp
  src/captionButton.cpp
  src/windowControls.cpp
  src/icons.cpp
  src/edgeGrain.cpp
  src/pointerCursors.cpp
  src/installInfo.cpp
  src/updateSignature.cpp
  src/updateInstaller.cpp
  src/credentialStore.cpp
  src/ammoliteClient.cpp
  src/palette.cpp
  src/gameCatalog.cpp
  src/accountView.cpp
  src/signInDialog.cpp
  src/darkTitleBar.cpp
  src/userMenuButton.cpp
  src/libraryPane.cpp
  src/gamePage.cpp
  src/pluginRowDelegate.cpp
  src/pluginsPane.cpp
  src/settingsPane.cpp
  src/settingsPage.cpp
  src/attributionsView.cpp
  src/updateOffer.cpp
  src/updateSheet.cpp
  src/installLibrary.cpp
  src/installJob.cpp
  src/installSheet.cpp
  src/gameLoginStore.cpp
  src/communityServerFeed.cpp
  src/communityServers.cpp
  src/gameLoginDialog.cpp
  src/sessionHealing.cpp
  src/sessionLayout.cpp
  src/sessionReport.cpp
  src/sessionProcesses.cpp
  src/sessionProfiles.cpp
  src/thwargLauncherImport.cpp
  src/sessionsPage.cpp
  src/turbineLauncher.cpp
  src/mainWindow.cpp
  ${CMAKE_CURRENT_BINARY_DIR}/ankh.rc
)

target_include_directories(ankh PRIVATE src ${CMAKE_CURRENT_BINARY_DIR})
target_link_libraries(ankh PRIVATE Qt6::Widgets Qt6::Svg Qt6::SvgWidgets Qt6::Network Qt6::Xml dwmapi bcrypt advapi32 ntdll)
target_compile_definitions(ankh PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN)

file(GLOB glyphFiles CONFIGURE_DEPENDS assets/glyphs/*.svg)
file(GLOB textureFiles CONFIGURE_DEPENDS assets/textures/*.png)
set(resourceFiles assets/ankhWordmarkGold.svg assets/ankh.ico assets/updatePublicKeys.txt ${glyphFiles} ${textureFiles} licenses/lgpl-3.0.txt licenses/gpl-3.0.txt licenses/innoSetup.txt)
foreach(resourceFile IN LISTS resourceFiles)
  get_filename_component(resourceName "${resourceFile}" NAME)
  get_filename_component(resourceFolder "${resourceFile}" DIRECTORY)
  get_filename_component(resourceFolder "${resourceFolder}" NAME)
  if(resourceFolder STREQUAL "glyphs" OR resourceFolder STREQUAL "textures" OR resourceFolder STREQUAL "licenses")
    set_source_files_properties(${resourceFile} PROPERTIES QT_RESOURCE_ALIAS ${resourceFolder}/${resourceName})
  else()
    set_source_files_properties(${resourceFile} PROPERTIES QT_RESOURCE_ALIAS ${resourceName})
  endif()
endforeach()
set_source_files_properties(${CMAKE_CURRENT_BINARY_DIR}/thirdParty.json PROPERTIES QT_RESOURCE_ALIAS thirdParty.json)
qt_add_resources(ankh resources PREFIX "/" FILES ${resourceFiles} ${CMAKE_CURRENT_BINARY_DIR}/thirdParty.json)

enable_testing()
qt_add_executable(updateSignatureTest tests/updateSignatureTest.cpp src/updateSignature.cpp src/fatal.cpp)
target_include_directories(updateSignatureTest PRIVATE src)
target_link_libraries(updateSignatureTest PRIVATE Qt6::Test Qt6::Widgets bcrypt)
target_compile_definitions(updateSignatureTest PRIVATE "ANKH_FIXTURE_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures\"")
add_test(NAME updateSignature COMMAND updateSignatureTest)

qt_add_executable(pointerCursorsTest tests/pointerCursorsTest.cpp src/pointerCursors.cpp)
target_include_directories(pointerCursorsTest PRIVATE src)
target_link_libraries(pointerCursorsTest PRIVATE Qt6::Test Qt6::Widgets)
add_test(NAME pointerCursors COMMAND pointerCursorsTest)
set_tests_properties(pointerCursors PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

qt_add_executable(ammoliteClientTest tests/ammoliteClientTest.cpp src/ammoliteClient.cpp src/fatal.cpp)
target_include_directories(ammoliteClientTest PRIVATE src)
target_link_libraries(ammoliteClientTest PRIVATE Qt6::Test Qt6::Network Qt6::Widgets)
target_compile_definitions(ammoliteClientTest PRIVATE "ANKH_FIXTURE_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures\"")
add_test(NAME ammoliteClient COMMAND ammoliteClientTest)

qt_add_executable(credentialStoreTest tests/credentialStoreTest.cpp src/credentialStore.cpp src/fatal.cpp)
target_include_directories(credentialStoreTest PRIVATE src)
target_link_libraries(credentialStoreTest PRIVATE Qt6::Test Qt6::Widgets advapi32)
add_test(NAME credentialStore COMMAND credentialStoreTest)

qt_add_executable(gameCatalogTest tests/gameCatalogTest.cpp src/gameCatalog.cpp src/ammoliteClient.cpp src/fatal.cpp)
target_include_directories(gameCatalogTest PRIVATE src)
target_link_libraries(gameCatalogTest PRIVATE Qt6::Test Qt6::Network Qt6::Widgets)
add_test(NAME gameCatalog COMMAND gameCatalogTest)

qt_add_executable(updateOfferTest tests/updateOfferTest.cpp src/updateOffer.cpp src/calendarVersion.cpp src/fatal.cpp)
target_include_directories(updateOfferTest PRIVATE src)
target_link_libraries(updateOfferTest PRIVATE Qt6::Test Qt6::Network Qt6::Widgets)
add_test(NAME updateOffer COMMAND updateOfferTest)

qt_add_executable(signInDialogTest tests/signInDialogTest.cpp src/signInDialog.cpp src/darkTitleBar.cpp)
target_include_directories(signInDialogTest PRIVATE src)
target_link_libraries(signInDialogTest PRIVATE Qt6::Test Qt6::Widgets dwmapi)
add_test(NAME signInDialog COMMAND signInDialogTest)
set_tests_properties(signInDialog PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

qt_add_executable(userMenuButtonTest tests/userMenuButtonTest.cpp src/userMenuButton.cpp src/icons.cpp src/fatal.cpp)
target_include_directories(userMenuButtonTest PRIVATE src)
target_link_libraries(userMenuButtonTest PRIVATE Qt6::Test Qt6::Widgets Qt6::Svg)
add_test(NAME userMenuButton COMMAND userMenuButtonTest)
set_tests_properties(userMenuButton PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

qt_add_executable(installLibraryTest tests/installLibraryTest.cpp src/installLibrary.cpp src/installInfo.cpp src/ammoliteClient.cpp src/fatal.cpp)
target_include_directories(installLibraryTest PRIVATE src)
target_link_libraries(installLibraryTest PRIVATE Qt6::Test Qt6::Network Qt6::Widgets)
add_test(NAME installLibrary COMMAND installLibraryTest)

qt_add_executable(installJobTest tests/installJobTest.cpp src/installJob.cpp src/installLibrary.cpp src/installInfo.cpp src/gameCatalog.cpp src/ammoliteClient.cpp src/fatal.cpp)
target_include_directories(installJobTest PRIVATE src)
target_link_libraries(installJobTest PRIVATE Qt6::Test Qt6::Network Qt6::Widgets)
target_compile_definitions(installJobTest PRIVATE "ANKH_FIXTURE_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures\"")
add_test(NAME installJob COMMAND installJobTest)

qt_add_executable(libraryPaneTest tests/libraryPaneTest.cpp src/libraryPane.cpp src/palette.cpp src/gameCatalog.cpp src/ammoliteClient.cpp src/icons.cpp src/fatal.cpp)
qt_add_resources(libraryPaneTest libraryPaneGlyphs PREFIX "/" FILES ${glyphFiles})
target_include_directories(libraryPaneTest PRIVATE src)
target_link_libraries(libraryPaneTest PRIVATE Qt6::Test Qt6::Network Qt6::Widgets Qt6::Svg)
add_test(NAME libraryPane COMMAND libraryPaneTest)
set_tests_properties(libraryPane PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

qt_add_executable(pluginsPaneTest tests/pluginsPaneTest.cpp src/pluginsPane.cpp src/pluginRowDelegate.cpp src/gameCatalog.cpp src/fatal.cpp src/palette.cpp)
qt_add_resources(pluginsPaneTest pluginsPaneGlyphs PREFIX "/" FILES ${glyphFiles})
target_include_directories(pluginsPaneTest PRIVATE src)
target_link_libraries(pluginsPaneTest PRIVATE Qt6::Test Qt6::Network Qt6::Widgets)
add_test(NAME pluginsPane COMMAND pluginsPaneTest)
qt_add_executable(gamePageTest tests/gamePageTest.cpp src/gamePage.cpp src/pluginsPane.cpp src/pluginRowDelegate.cpp src/palette.cpp src/icons.cpp src/gameCatalog.cpp src/fatal.cpp)
qt_add_resources(gamePageTest gamePageGlyphs PREFIX "/" FILES ${glyphFiles})
target_include_directories(gamePageTest PRIVATE src)
target_link_libraries(gamePageTest PRIVATE Qt6::Test Qt6::Network Qt6::Widgets Qt6::Svg)
add_test(NAME gamePage COMMAND gamePageTest)
set_tests_properties(pluginsPane PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

qt_add_executable(gameLoginStoreTest tests/gameLoginStoreTest.cpp src/gameLoginStore.cpp src/credentialStore.cpp src/fatal.cpp)
target_include_directories(gameLoginStoreTest PRIVATE src)
target_link_libraries(gameLoginStoreTest PRIVATE Qt6::Test Qt6::Widgets advapi32)
add_test(NAME gameLoginStore COMMAND gameLoginStoreTest)

qt_add_executable(communityServersTest tests/communityServersTest.cpp src/communityServers.cpp)
target_include_directories(communityServersTest PRIVATE src)
target_link_libraries(communityServersTest PRIVATE Qt6::Test Qt6::Core)
target_compile_definitions(communityServersTest PRIVATE "ANKH_FIXTURE_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures\"")
add_test(NAME communityServers COMMAND communityServersTest)

qt_add_executable(sessionTarget WIN32 tests/sessionTarget.cpp)
target_link_libraries(sessionTarget PRIVATE Qt6::Widgets)
qt_add_executable(sessionProcessesTest tests/sessionProcessesTest.cpp src/sessionProcesses.cpp src/fatal.cpp)
target_include_directories(sessionProcessesTest PRIVATE src)
target_link_libraries(sessionProcessesTest PRIVATE Qt6::Test Qt6::Widgets ntdll)
add_dependencies(sessionProcessesTest sessionTarget)
add_test(NAME sessionProcesses COMMAND sessionProcessesTest)
qt_add_executable(sessionsPageTest tests/sessionsPageTest.cpp src/sessionsPage.cpp src/sessionProcesses.cpp src/sessionProfiles.cpp src/darkTitleBar.cpp src/fatal.cpp)
target_include_directories(sessionsPageTest PRIVATE src)
target_link_libraries(sessionsPageTest PRIVATE Qt6::Test Qt6::Widgets dwmapi ntdll)
add_test(NAME sessionsPage COMMAND sessionsPageTest)
qt_add_executable(sessionProfilesTest tests/sessionProfilesTest.cpp src/sessionProfiles.cpp src/fatal.cpp)
target_include_directories(sessionProfilesTest PRIVATE src)
target_link_libraries(sessionProfilesTest PRIVATE Qt6::Test Qt6::Widgets)
add_test(NAME sessionProfiles COMMAND sessionProfilesTest)
qt_add_executable(thwargLauncherImportTest tests/thwargLauncherImportTest.cpp src/thwargLauncherImport.cpp src/sessionProfiles.cpp src/communityServers.cpp src/fatal.cpp)
target_include_directories(thwargLauncherImportTest PRIVATE src)
target_link_libraries(thwargLauncherImportTest PRIVATE Qt6::Test Qt6::Widgets)
add_test(NAME thwargLauncherImport COMMAND thwargLauncherImportTest)

qt_add_executable(communityServerFeedTest tests/communityServerFeedTest.cpp src/communityServerFeed.cpp src/communityServers.cpp src/fatal.cpp)
target_include_directories(communityServerFeedTest PRIVATE src)
target_link_libraries(communityServerFeedTest PRIVATE Qt6::Test Qt6::Network Qt6::Widgets)
target_compile_definitions(communityServerFeedTest PRIVATE "ANKH_FIXTURE_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures\"")
add_test(NAME communityServerFeed COMMAND communityServerFeedTest)

qt_add_executable(turbineLauncherTest tests/turbineLauncherTest.cpp src/turbineLauncher.cpp)
target_include_directories(turbineLauncherTest PRIVATE src)
target_link_libraries(turbineLauncherTest PRIVATE Qt6::Test Qt6::Network Qt6::Xml Qt6::Widgets)
add_test(NAME turbineLauncher COMMAND turbineLauncherTest)

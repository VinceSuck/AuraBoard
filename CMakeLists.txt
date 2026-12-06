cmake_minimum_required(VERSION 3.21)

project(AuraBoard
    VERSION 0.1.0
    DESCRIPTION "A moodboard and visual workspace for Linux"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS
    Core
    Gui
    Qml
    Quick
    QuickControls2
    Svg
    Concurrent
    Test
)

qt_standard_project_setup(REQUIRES 6.5)

# ---------------------------------------------------------------------------
# Backend library (shared by the application and the tests)
# ---------------------------------------------------------------------------
set(AURABOARD_SOURCES
    src/application/ApplicationController.cpp
    src/application/ApplicationController.h
    src/canvas/CanvasGrid.cpp
    src/canvas/CanvasGrid.h
    src/canvas/CanvasItem.cpp
    src/canvas/CanvasItem.h
    src/canvas/CanvasModel.cpp
    src/canvas/CanvasModel.h
    src/export/ExportManager.cpp
    src/export/ExportManager.h
    src/image/ImageManager.cpp
    src/image/ImageManager.h
    src/project/ProjectData.h
    src/project/ProjectManager.cpp
    src/project/ProjectManager.h
    src/settings/SettingsManager.cpp
    src/settings/SettingsManager.h
    src/theme/ThemeController.cpp
    src/theme/ThemeController.h
    src/undo/Commands.cpp
    src/undo/Commands.h
    src/undo/UndoManager.cpp
    src/undo/UndoManager.h
)

add_library(auraboard_core STATIC ${AURABOARD_SOURCES})
target_include_directories(auraboard_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(auraboard_core PUBLIC
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    Qt6::Svg
    Qt6::Concurrent
)
target_compile_definitions(auraboard_core PUBLIC
    AURABOARD_VERSION="${PROJECT_VERSION}"
)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(auraboard_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

# ---------------------------------------------------------------------------
# Application
# ---------------------------------------------------------------------------
qt_add_executable(AuraBoard src/main.cpp)
set_target_properties(AuraBoard PROPERTIES OUTPUT_NAME auraboard)
target_link_libraries(AuraBoard PRIVATE
    auraboard_core
    Qt6::QuickControls2
)

set(AURABOARD_QML_FILES
    qml/Main.qml
    qml/components/AppMenu.qml
    qml/components/AppToolbar.qml
    qml/components/AuraButton.qml
    qml/components/AuraComboBox.qml
    qml/components/AuraDialog.qml
    qml/components/AuraSlider.qml
    qml/components/AuraSwitch.qml
    qml/components/AuraTextField.qml
    qml/components/CanvasObject.qml
    qml/components/CanvasView.qml
    qml/components/ContextMenu.qml
    qml/components/EmptyState.qml
    qml/components/Icon.qml
    qml/components/IconButton.qml
    qml/components/ImageObject.qml
    qml/components/InspectorNumber.qml
    qml/components/InspectorSection.qml
    qml/components/NoteObject.qml
    qml/components/PropertiesPanel.qml
    qml/components/SelectionOverlay.qml
    qml/components/Stat.qml
    qml/components/StatusBar.qml
    qml/components/Toast.qml
    qml/components/ToolbarGroup.qml
    qml/dialogs/AboutDialog.qml
    qml/dialogs/ErrorDialog.qml
    qml/dialogs/ExportDialog.qml
    qml/dialogs/SaveChangesDialog.qml
    qml/dialogs/SettingsDialog.qml
    qml/dialogs/ShortcutsDialog.qml
)

set(AURABOARD_ASSET_FILES
    assets/fonts/Roboto-Regular.ttf
    assets/fonts/Roboto-Medium.ttf
    assets/fonts/Roboto-Bold.ttf
    assets/fonts/MaterialIconsRound.ttf
    assets/icons/auraboard.svg
)

qt_add_resources(AuraBoard "auraboard_resources"
    PREFIX "/"
    FILES
        ${AURABOARD_QML_FILES}
        ${AURABOARD_ASSET_FILES}
)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(AuraBoard PRIVATE -Wall -Wextra -Wpedantic)
endif()

# ---------------------------------------------------------------------------
# Tests
# ---------------------------------------------------------------------------
enable_testing()

add_executable(tst_auraboard tests/tst_auraboard.cpp)
target_link_libraries(tst_auraboard PRIVATE auraboard_core Qt6::Test)
add_test(NAME auraboard_tests COMMAND tst_auraboard)
set_tests_properties(auraboard_tests PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)

add_executable(tst_ui tests/tst_ui.cpp)
target_link_libraries(tst_ui PRIVATE auraboard_core Qt6::QuickControls2 Qt6::Test)
qt_add_resources(tst_ui "auraboard_ui_resources"
    PREFIX "/"
    FILES
        ${AURABOARD_QML_FILES}
        ${AURABOARD_ASSET_FILES}
)
add_test(NAME auraboard_ui_tests COMMAND tst_ui)
set_tests_properties(auraboard_ui_tests PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)

# ---------------------------------------------------------------------------
# Install
# ---------------------------------------------------------------------------
include(GNUInstallDirs)
install(TARGETS AuraBoard RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES data/org.auraboard.AuraBoard.desktop
    DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES data/org.auraboard.AuraBoard.metainfo.xml
    DESTINATION ${CMAKE_INSTALL_DATADIR}/metainfo)
install(FILES data/org.auraboard.AuraBoard.mime.xml
    DESTINATION ${CMAKE_INSTALL_DATADIR}/mime/packages)
install(FILES assets/icons/auraboard.svg
    DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps
    RENAME org.auraboard.AuraBoard.svg)
install(FILES LICENSE THIRD_PARTY_NOTICES.md
    DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/auraboard)

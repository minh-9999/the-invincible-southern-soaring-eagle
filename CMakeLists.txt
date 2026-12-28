cmake_minimum_required(VERSION 3.16)

project(The-Invincible-Southern-Soaring-Eagle VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets LinguistTools Multimedia)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets LinguistTools Multimedia)

# List of translation source files (.ts)
set(
    TS_FILES
    translations/chess_kr.ts
    translations/chess_ja.ts
    translations/chess_fr.ts
    translations/chess_pt.ts
    translations/chess_es.ts
    translations/chess_ru.ts
)

# Source files organized by module
set(
    CHESS_SOURCES

    src/board/BoardGameIO.cpp
    src/board/BoardGameIO.h
    src/board/BoardGameIO_internal.h
    src/board/GameCbrCblIO.cpp
    src/board/GamePgnIO.cpp
    src/board/GameXqfIO.cpp
    src/board/GameMxqChePfcIO.cpp

    src/board/BoardMenus.cpp
    src/board/BoardMoveLogic.cpp
    src/board/BoardMoveLogic.h
    src/board/BoardMenus.h
    src/board/BoardPositionData.cpp
    src/board/BoardPositionData.h

    src/board/BoardImageEffects.cpp
    src/board/BoardImageEffects.h
    src/board/BoardBookMoveDialog.cpp
    src/board/BoardBookMoveDialog.h
    src/board/BoardRenderer.cpp
    src/board/BoardRenderer.h
    src/board/BoardMoveRecord.h
    src/board/EngineAnalysisArrow.h
    src/board/BoardAssetManager.cpp
    src/board/BoardAssetManager.h
    src/board/BoardGridDetector.cpp
    src/board/BoardGridDetector.h

    src/dialogs/CblLibraryDialog.cpp
    src/dialogs/CblLibraryDialog.h

    src/engine/UciAnalysisSession.cpp
    src/engine/UciAnalysisSession.h

    src/xiangqi/ChessBoardWidget.h
    src/xiangqi/ChessBoardWidget.cpp
    src/xiangqi/Piece.h
    src/xiangqi/PieceLoader.cpp
    src/xiangqi/PieceLoader.h
    src/xiangqi/MoveGenerator.cpp
    src/xiangqi/MoveGenerator.h

    src/widgets/BackgroundWidget.cpp
    src/widgets/BackgroundWidget.h
    src/widgets/clockwidget.cpp
    src/widgets/clockwidget.h
    src/widgets/CustomToolBar.cpp
    src/widgets/CustomToolBar.h
)

set(
    MENUS_SOURCES
    src/menus/menu_utils.cpp
    src/menus/menu_utils.h
    src/menus/menu_file.cpp
    src/menus/menu_file.h
    src/menus/menu_position.cpp
    src/menus/menu_position.h
    src/menus/menu_move.cpp
    src/menus/menu_move.h
    src/menus/menu_engine.cpp
    src/menus/menu_engine.h
    src/menus/menu_book.cpp
    src/menus/menu_book.h
    src/menus/menu_connection.cpp
    src/menus/menu_connection.h
    src/menus/menu_settings.cpp
    src/menus/menu_settings.h
    src/menus/menu_view.cpp
    src/menus/menu_view.h
    src/menus/menu_help.cpp
    src/menus/menu_help.h
    src/menus/menu_language.cpp
    src/menus/menu_language.h
)

set(
    UI_SOURCES
    src/ui/mainwindow.cpp
    src/ui/mainwindow.h
)

set(
    GAME_SOURCES
    src/game/player.h
)

set(
    DIALOGS_SOURCES
    src/dialogs/engine_settings_dialog.cpp
    src/dialogs/engine_settings_dialog.h
    src/dialogs/engine_branch_settings_dialog.cpp
    src/dialogs/engine_branch_settings_dialog.h
    src/dialogs/engine_tournament_dialog.cpp
    src/dialogs/engine_tournament_dialog.h
    src/dialogs/book_settings_dialog.cpp
    src/dialogs/book_settings_dialog.h
)

set(
    DOCKS_SOURCES
    src/docks/dock_style.cpp
    src/docks/dock_style.h
    src/docks/book_dock.cpp
    src/docks/book_dock_helpers.h
    src/docks/secondary_book_dock.cpp
    src/docks/engine_dock.cpp
    src/docks/secondary_engine_dock.cpp
    src/docks/movelist_dock.cpp
)

set(
    UTILS_SOURCES
    src/utils/logger.h
    src/utils/logger.cpp
)

set(
    UIS
    src/ui/mainwindow.ui
)

set(
    PROJECT_SOURCES
    src/main.cpp
    ${CHESS_SOURCES}
    ${MENUS_SOURCES}
    ${UI_SOURCES}
    ${GAME_SOURCES}
    ${DIALOGS_SOURCES}
    ${DOCKS_SOURCES}
    ${UTILS_SOURCES}
    ${UIS}
    resources.qrc
    ${TS_FILES}
)

# Optional Windows icon
if(WIN32)
    list(APPEND PROJECT_SOURCES app_icon.rc)
endif()

if(${QT_VERSION_MAJOR} GREATER_EQUAL 6)

  qt_add_executable(
      chess
      MANUAL_FINALIZATION
      ${PROJECT_SOURCES}
  )

  qt_add_translations(chess
      TS_FILES ${TS_FILES}
      QM_FILES_OUTPUT_VARIABLE QM_FILES
  )

else()
    if(ANDROID)
        add_library(chess SHARED
            ${PROJECT_SOURCES}
        )
    else()
        add_executable(chess
          ${PROJECT_SOURCES}
        )
    endif()

    qt5_create_translation(QM_FILES ${CMAKE_SOURCE_DIR} ${TS_FILES})
endif()

target_include_directories(chess PRIVATE
    "${CMAKE_BINARY_DIR}/chess_autogen/include"
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/src/board
    ${CMAKE_SOURCE_DIR}/src/xiangqi
    ${CMAKE_SOURCE_DIR}/src/menus
    ${CMAKE_SOURCE_DIR}/src/ui
    ${CMAKE_SOURCE_DIR}/src/game
    ${CMAKE_SOURCE_DIR}/src/dialogs
    ${CMAKE_SOURCE_DIR}/src/utils
)

target_link_libraries(
  chess
  PRIVATE Qt${QT_VERSION_MAJOR}::Widgets
  PRIVATE Qt${QT_VERSION_MAJOR}::Multimedia
  PRIVATE Qt${QT_VERSION_MAJOR}::Core
)

add_compile_definitions(QT_MESSAGELOGCONTEXT)

# Qt for iOS sets MACOSX_BUNDLE_GUI_IDENTIFIER automatically since Qt 6.1.
# If you are developing for iOS or macOS you should consider setting an
# explicit, fixed bundle identifier manually though.
if(${QT_VERSION} VERSION_LESS 6.1.0)
  set(BUNDLE_ID_OPTION MACOSX_BUNDLE_GUI_IDENTIFIER com.example.chess)
endif()

set_target_properties(chess PROPERTIES
    ${BUNDLE_ID_OPTION}
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE FALSE
)

# Copy external assets next to the executable so they are loaded from disk
# instead of being embedded in the binary via Qt resources.
add_custom_command(TARGET chess POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/img" "$<TARGET_FILE_DIR:chess>/img"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/sound" "$<TARGET_FILE_DIR:chess>/sound"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/resources" "$<TARGET_FILE_DIR:chess>/resources"
    COMMENT "Copying external assets (img, sound, resources) to output directory"
)

include(GNUInstallDirs)

install(TARGETS chess
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

if(QT_VERSION_MAJOR EQUAL 6)
    qt_finalize_executable(chess)
endif()

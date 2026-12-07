cmake_minimum_required(VERSION 3.16)

# The version comes from the top-level project() declaration so it is defined
# in exactly one place.
set(PROJECT_SOURCES
    main.cpp
    pe_viewer.ui
    pe_viewer.qrc
    pe_viewer.h
    pe_viewer.cpp
    language_manager.h
    language_manager.cpp
    editor_host.h
    editor_host.cpp
    editor_registration.h
    editor_registration.cpp
    dialogs/about_dialog.h
    dialogs/about_dialog.cpp
)

# Sources outside the executable target that contain translatable strings.
set(TRANSLATION_SOURCES
    ${PROJECT_SOURCES}
    ../editorsupport/editor.cpp
    ../editorsupport/editor.h
    ../editorsupport/editor_view.h
    ../editorsupport/editor_view_registry.cpp
    ../editorsupport/editor_view_registry.h
    ../editors/pe_editor.cpp
    ../editors/pe_editor.h
    ../editors/dependency_tree_editor_view.cpp
    ../editors/dependency_tree_editor_view.h
    ../editors/exports_editor_view.cpp
    ../editors/exports_editor_view.h
    ../editors/headers_editor_view.cpp
    ../editors/headers_editor_view.h
    ../editors/imports_editor_view.cpp
    ../editors/imports_editor_view.h
    ../editors/relocations_editor_view.cpp
    ../editors/relocations_editor_view.h
    ../editors/sections_editor_view.cpp
    ../editors/sections_editor_view.h
    ../components/active_module_controller.cpp
    ../components/active_module_controller.h
    ../components/active_module_selector.cpp
    ../components/active_module_selector.h
    ../components/dependency_tree_delegate.cpp
    ../components/dependency_tree_delegate.h
    ../components/dependency_tree_model.cpp
    ../components/dependency_tree_model.h
    ../components/dependency_tree_view.cpp
    ../components/dependency_tree_view.h
    ../components/dependency_tree_widget.cpp
    ../components/dependency_tree_widget.h
    ../components/disassembly_table.cpp
    ../components/disassembly_table.h
    ../components/disassembly_table_delegate.cpp
    ../components/disassembly_table_delegate.h
    ../components/disassembly_table_model.cpp
    ../components/disassembly_table_model.h
    ../components/exports_widget.cpp
    ../components/exports_widget.h
    ../components/header_table_widget.cpp
    ../components/header_table_widget.h
    ../components/imports_widget.cpp
    ../components/imports_widget.h
    ../components/navigation_tree_widget.cpp
    ../components/navigation_tree_widget.h
    ../components/pe_headers_widget.cpp
    ../components/pe_headers_widget.h
    ../components/relocations_widget.cpp
    ../components/relocations_widget.h
    ../components/sections_widget.cpp
    ../components/sections_widget.h
)

set(TS_FILES
    "${CMAKE_CURRENT_SOURCE_DIR}/translations/pe_viewer_zh_cn.ts"
)
set(QM_FILES)
set(TRANSLATION_RESOURCE_ENTRIES)
foreach(TS_FILE IN LISTS TS_FILES)
    get_filename_component(TRANSLATION_NAME "${TS_FILE}" NAME_WE)
    set(QM_FILE "${CMAKE_CURRENT_BINARY_DIR}/${TRANSLATION_NAME}.qm")
    add_custom_command(OUTPUT "${QM_FILE}"
        COMMAND Qt${QT_VERSION_MAJOR}::lrelease "${TS_FILE}" -nounfinished -qm "${QM_FILE}"
        DEPENDS "${TS_FILE}"
        VERBATIM
    )
    list(APPEND QM_FILES "${QM_FILE}")
    string(APPEND TRANSLATION_RESOURCE_ENTRIES
        "        <file alias=\"${TRANSLATION_NAME}.qm\">${QM_FILE}</file>\n")
endforeach()
configure_file(translations.qrc.in translations.qrc @ONLY)

add_custom_target(peviewer_translations DEPENDS ${QM_FILES})
add_custom_target(peviewer_lupdate
    COMMAND Qt${QT_VERSION_MAJOR}::lupdate ${TRANSLATION_SOURCES}
        -no-obsolete -locations relative -ts ${TS_FILES}
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    COMMENT "Updating PeViewer translation catalogs"
    VERBATIM
)

add_executable(${PROJECT_NAME} ${PROJECT_SOURCES}
    "${CMAKE_CURRENT_BINARY_DIR}/translations.qrc"
)

if(WIN32)
    # Embed the logo as the executable icon. Forward slashes are required
    # because the resource compiler treats backslash sequences as escapes.
    string(REPLACE "\\" "/" PEVIEWER_ICON_PATH
        "${CMAKE_CURRENT_SOURCE_DIR}/resources/icons/logo.ico")
    # VERSIONINFO needs four numeric components; PROJECT_VERSION may have three.
    set(PEVIEWER_VERSION_TWEAK "${PROJECT_VERSION_TWEAK}")
    if(NOT PEVIEWER_VERSION_TWEAK)
        set(PEVIEWER_VERSION_TWEAK 0)
    endif()
    set(PEVIEWER_WINDOWS_FILE_VERSION
        "${PROJECT_VERSION_MAJOR},${PROJECT_VERSION_MINOR},${PROJECT_VERSION_PATCH},${PEVIEWER_VERSION_TWEAK}")
    configure_file(resources/peviewer.rc.in
        "${CMAKE_CURRENT_BINARY_DIR}/peviewer.rc" @ONLY)
    target_sources(${PROJECT_NAME}
        PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/peviewer.rc")
endif()

set_target_properties(${PROJECT_NAME} PROPERTIES
    WIN32_EXECUTABLE TRUE
    AUTORCC ON
    FOLDER "app"
)
add_dependencies(${PROJECT_NAME} peviewer_translations)

target_include_directories(${PROJECT_NAME} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_definitions(${PROJECT_NAME} PRIVATE PEVIEWER_VERSION="${PROJECT_VERSION}")

target_link_libraries(${PROJECT_NAME}
    PRIVATE
        editors
        components
        editorsupport
        parse
        document
        datasource
        dependencies
        SARibbonBar::SARibbonBar
    PUBLIC
        Qt::Core
        Qt::Gui
        Qt::Widgets
)

install(TARGETS ${PROJECT_NAME} RUNTIME DESTINATION .)

if(WIN32)
    # Use the deployment tool from the same Qt installation as the application.
    get_target_property(QMAKE_EXECUTABLE Qt${QT_VERSION_MAJOR}::qmake IMPORTED_LOCATION)
    get_filename_component(QT_BIN_DIR "${QMAKE_EXECUTABLE}" DIRECTORY)
    find_program(WINDEPLOYQT_EXECUTABLE NAMES windeployqt
        HINTS "${QT_BIN_DIR}"
        NO_DEFAULT_PATH
    )
    if(NOT WINDEPLOYQT_EXECUTABLE)
        message(FATAL_ERROR "windeployqt.exe was not found in ${QT_BIN_DIR}")
    endif()

    # Scan the build executable and deploy dependencies only during installation.
    # Resolve the install prefix at install time to support --prefix.
    install(CODE "
        execute_process(
            COMMAND \"${WINDEPLOYQT_EXECUTABLE}\"
                $<IF:$<CONFIG:Debug>,--debug,--release>
                --dir \"\$ENV{DESTDIR}\${CMAKE_INSTALL_PREFIX}\"
                \"$<TARGET_FILE:${PROJECT_NAME}>\"
            RESULT_VARIABLE deploy_result
        )
        if(NOT \"\${deploy_result}\" STREQUAL \"0\")
            message(FATAL_ERROR \"windeployqt failed: \${deploy_result}\")
        endif()
    ")
endif()


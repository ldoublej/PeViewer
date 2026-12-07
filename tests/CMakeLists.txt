# Keep test temporary files inside the build tree. Some restricted/sandboxed
# environments run test binaries at a low integrity level, where the system
# temp directory is not writable.
file(MAKE_DIRECTORY "${CMAKE_SOURCE_DIR}/out/tmp")

# Deploy the Qt runtime next to the test executables so ctest does not depend
# on the Qt installation being present in PATH.
if(WIN32)
    get_target_property(QMAKE_EXECUTABLE Qt${QT_VERSION_MAJOR}::qmake IMPORTED_LOCATION)
    get_filename_component(QT_BIN_DIR "${QMAKE_EXECUTABLE}" DIRECTORY)
    get_filename_component(QT_PREFIX_DIR "${QT_BIN_DIR}/.." ABSOLUTE)
    find_program(WINDEPLOYQT_EXECUTABLE NAMES windeployqt
        HINTS "${QT_BIN_DIR}"
        NO_DEFAULT_PATH
    )
    if(NOT WINDEPLOYQT_EXECUTABLE)
        message(FATAL_ERROR "windeployqt.exe was not found in ${QT_BIN_DIR}")
    endif()
endif()

function(deploy_qt_runtime target)
    if(NOT WIN32)
        return()
    endif()
    add_custom_command(TARGET ${target} POST_BUILD
        COMMAND "${WINDEPLOYQT_EXECUTABLE}"
            $<IF:$<CONFIG:Debug>,--debug,--release>
            --no-translations
            --no-system-d3d-compiler
            --no-opengl-sw
            --no-compiler-runtime
            --dir "$<TARGET_FILE_DIR:${target}>"
            "$<TARGET_FILE:${target}>"
        COMMAND "${CMAKE_COMMAND}" -E make_directory
            "$<TARGET_FILE_DIR:${target}>/platforms"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different
            "${QT_PREFIX_DIR}/plugins/platforms/$<IF:$<CONFIG:Debug>,qoffscreend.dll,qoffscreen.dll>"
            "$<TARGET_FILE_DIR:${target}>/platforms/$<IF:$<CONFIG:Debug>,qoffscreend.dll,qoffscreen.dll>"
        COMMENT "Deploying Qt runtime for ${target}"
        VERBATIM
    )
endfunction()

add_executable(PeDataSourceTests pe_data_source_tests.cpp)
target_link_libraries(PeDataSourceTests PRIVATE datasource)

add_test(NAME PeDataSourceTests COMMAND PeDataSourceTests)

add_executable(PeParseTests pe_parse_tests.cpp)
target_link_libraries(PeParseTests PRIVATE parse)
add_test(NAME PeParseTests COMMAND PeParseTests)

add_executable(RelocationsTests relocations_tests.cpp)
target_link_libraries(RelocationsTests PRIVATE components Qt::Widgets parse)
add_test(NAME RelocationsTests COMMAND RelocationsTests)
set_tests_properties(RelocationsTests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

foreach(test IN ITEMS api_set module_locator dependency_graph pe_module_store)
    add_executable(${test}_tests ${test}_tests.cpp)
    target_link_libraries(${test}_tests PRIVATE dependencies)
    add_test(NAME ${test}_tests COMMAND ${test}_tests)
endforeach()

add_executable(EditorTests editor_tests.cpp)
target_link_libraries(EditorTests PRIVATE editorsupport)
add_test(NAME EditorTests COMMAND EditorTests)

add_executable(DocumentTests document_tests.cpp)
target_link_libraries(DocumentTests PRIVATE document)
add_test(NAME DocumentTests COMMAND DocumentTests)

add_executable(DependencyTreeModelTests dependency_tree_model_tests.cpp)
target_link_libraries(DependencyTreeModelTests PRIVATE components)
add_test(NAME DependencyTreeModelTests COMMAND DependencyTreeModelTests)

add_executable(DependencyTreeViewTests dependency_tree_view_tests.cpp)
target_link_libraries(DependencyTreeViewTests PRIVATE components Qt::Widgets)
add_test(NAME DependencyTreeViewTests COMMAND DependencyTreeViewTests)
set_tests_properties(DependencyTreeViewTests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(PeHeadersWidgetTests pe_headers_widget_tests.cpp)
target_link_libraries(PeHeadersWidgetTests PRIVATE components Qt::Widgets parse)
add_test(NAME PeHeadersWidgetTests COMMAND PeHeadersWidgetTests)
set_tests_properties(PeHeadersWidgetTests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(ImportsWidgetTests imports_widget_tests.cpp)
target_link_libraries(ImportsWidgetTests PRIVATE components Qt::Widgets parse)
add_test(NAME ImportsWidgetTests COMMAND ImportsWidgetTests)
set_tests_properties(ImportsWidgetTests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(SectionsWidgetTests sections_widget_tests.cpp)
target_link_libraries(SectionsWidgetTests PRIVATE components Qt::Widgets parse)
add_test(NAME SectionsWidgetTests COMMAND SectionsWidgetTests)
set_tests_properties(SectionsWidgetTests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(PeViewerUiTests
    pe_viewer_ui_tests.cpp
    ../src/peviewer/pe_viewer.cpp
    ../src/peviewer/pe_viewer.h
    ../src/peviewer/pe_viewer.ui
    ../src/peviewer/language_manager.cpp
    ../src/peviewer/language_manager.h
    ../src/peviewer/editor_host.cpp
    ../src/peviewer/editor_host.h
    ../src/peviewer/editor_registration.cpp
    ../src/peviewer/editor_registration.h
    ../src/peviewer/dialogs/about_dialog.cpp
    ../src/peviewer/dialogs/about_dialog.h
    ../src/peviewer/pe_viewer.qrc
    "${PROJECT_BINARY_DIR}/src/peviewer/translations.qrc"
)
set_target_properties(PeViewerUiTests PROPERTIES AUTORCC ON)
target_include_directories(PeViewerUiTests PRIVATE "${PROJECT_SOURCE_DIR}/src/peviewer")
target_compile_definitions(PeViewerUiTests PRIVATE PEVIEWER_VERSION="${PROJECT_VERSION}")
target_link_libraries(PeViewerUiTests PRIVATE editors Qt::Widgets document SARibbonBar::SARibbonBar)
add_dependencies(PeViewerUiTests peviewer_translations)
add_test(NAME PeViewerUiTests COMMAND PeViewerUiTests)
set_tests_properties(PeViewerUiTests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

foreach(test_target IN ITEMS
    PeDataSourceTests
    PeParseTests
    RelocationsTests
    api_set_tests
    module_locator_tests
    dependency_graph_tests
    pe_module_store_tests
    EditorTests
    DocumentTests
    DependencyTreeModelTests
    DependencyTreeViewTests
    PeHeadersWidgetTests
    ImportsWidgetTests
    SectionsWidgetTests
    PeViewerUiTests
)
    deploy_qt_runtime(${test_target})
endforeach()

# Interactive visual preview; not registered with CTest because it runs an event loop.
add_executable(NavigationTreeDemo navigation_tree_demo.cpp navigation_tree_demo.qrc)
set_target_properties(NavigationTreeDemo PROPERTIES AUTORCC ON WIN32_EXECUTABLE TRUE)
target_link_libraries(NavigationTreeDemo PRIVATE components Qt::Widgets)

# Interactive preview for the disassembly table; not registered with CTest.
add_executable(DisassemblyTableDemo disassembly_table_demo.cpp)
set_target_properties(DisassemblyTableDemo PROPERTIES WIN32_EXECUTABLE TRUE)
target_link_libraries(DisassemblyTableDemo PRIVATE components Qt::Widgets)

# Keep every executable defined in this directory in the IDE's tests folder.
set_target_properties(
    PeDataSourceTests
    PeParseTests
    RelocationsTests
    api_set_tests
    module_locator_tests
    dependency_graph_tests
    pe_module_store_tests
    EditorTests
    DocumentTests
    DependencyTreeModelTests
    DependencyTreeViewTests
    PeHeadersWidgetTests
    ImportsWidgetTests
    SectionsWidgetTests
    PeViewerUiTests
    NavigationTreeDemo
    DisassemblyTableDemo
    PROPERTIES FOLDER "tests"
)

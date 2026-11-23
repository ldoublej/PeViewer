add_executable(PeDataSourceTests pe_data_source_tests.cpp)
target_link_libraries(PeDataSourceTests PRIVATE datasource)

add_test(NAME PeDataSourceTests COMMAND PeDataSourceTests)

add_executable(PeParseTests pe_parse_tests.cpp)
target_link_libraries(PeParseTests PRIVATE parse)
add_test(NAME PeParseTests COMMAND PeParseTests)

foreach(test IN ITEMS api_set module_locator dependency_graph pe_module_store)
    add_executable(${test}_tests ${test}_tests.cpp)
    target_link_libraries(${test}_tests PRIVATE dependencies)
    add_test(NAME ${test}_tests COMMAND ${test}_tests)
endforeach()

add_executable(EditorTests editor_tests.cpp)
target_link_libraries(EditorTests PRIVATE editor)
add_test(NAME EditorTests COMMAND EditorTests)

add_executable(DocumentTests document_tests.cpp)
target_link_libraries(DocumentTests PRIVATE document)
add_test(NAME DocumentTests COMMAND DocumentTests)

add_executable(DependencyTreeModelTests
    dependency_tree_model_tests.cpp
    ../src/peviewer/components/dependency_tree_model.cpp
    ../src/peviewer/components/dependency_tree_model.h
)
target_include_directories(DependencyTreeModelTests PRIVATE "${PROJECT_SOURCE_DIR}/src/peviewer")
target_link_libraries(DependencyTreeModelTests PRIVATE dependencies)
add_test(NAME DependencyTreeModelTests COMMAND DependencyTreeModelTests)

add_executable(DependencyTreeViewTests
    dependency_tree_view_tests.cpp
    ../src/peviewer/components/dependency_tree_view.cpp
    ../src/peviewer/components/dependency_tree_view.h
)
target_include_directories(DependencyTreeViewTests PRIVATE "${PROJECT_SOURCE_DIR}/src/peviewer")
target_link_libraries(DependencyTreeViewTests PRIVATE Qt::Widgets)
add_test(NAME DependencyTreeViewTests COMMAND DependencyTreeViewTests)
set_tests_properties(DependencyTreeViewTests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(PeHeadersWidgetTests
    pe_headers_widget_tests.cpp
    ../src/peviewer/components/pe_headers_widget.cpp
    ../src/peviewer/components/pe_headers_widget.h
    ../src/peviewer/components/header_table_widget.cpp
    ../src/peviewer/components/header_table_widget.h
)
target_include_directories(PeHeadersWidgetTests PRIVATE "${PROJECT_SOURCE_DIR}/src/peviewer")
target_link_libraries(PeHeadersWidgetTests PRIVATE Qt::Widgets parse)
add_test(NAME PeHeadersWidgetTests COMMAND PeHeadersWidgetTests)
set_tests_properties(PeHeadersWidgetTests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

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
    ../src/peviewer/editors/pe_editor.cpp
    ../src/peviewer/editors/pe_editor.h
    ../src/peviewer/editors/dependency_tree_editor_view.cpp
    ../src/peviewer/editors/dependency_tree_editor_view.h
    ../src/peviewer/editors/headers_editor_view.cpp
    ../src/peviewer/editors/headers_editor_view.h
    ../src/peviewer/components/active_module_controller.cpp
    ../src/peviewer/components/active_module_controller.h
    ../src/peviewer/components/active_module_selector.cpp
    ../src/peviewer/components/active_module_selector.h
    ../src/peviewer/components/header_table_widget.cpp
    ../src/peviewer/components/header_table_widget.h
    ../src/peviewer/components/pe_headers_widget.cpp
    ../src/peviewer/components/pe_headers_widget.h
    ../src/peviewer/components/dependency_tree_widget.cpp
    ../src/peviewer/components/dependency_tree_widget.h
    ../src/peviewer/components/dependency_tree_view.cpp
    ../src/peviewer/components/dependency_tree_view.h
    ../src/peviewer/components/dependency_tree_model.cpp
    ../src/peviewer/components/dependency_tree_model.h
    ../src/peviewer/components/dependency_tree_delegate.cpp
    ../src/peviewer/components/dependency_tree_delegate.h
    "${PROJECT_BINARY_DIR}/src/peviewer/translations.qrc"
)
set_target_properties(PeViewerUiTests PROPERTIES AUTORCC ON)
target_include_directories(PeViewerUiTests PRIVATE "${PROJECT_SOURCE_DIR}/src/peviewer")
target_link_libraries(PeViewerUiTests PRIVATE Qt::Widgets document SARibbonBar::SARibbonBar)
add_dependencies(PeViewerUiTests peviewer_translations)
add_test(NAME PeViewerUiTests COMMAND PeViewerUiTests)
set_tests_properties(PeViewerUiTests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# Interactive visual preview; not registered with CTest because it runs an event loop.
add_executable(NavigationTreeDemo
    navigation_tree_demo.cpp
    navigation_tree_demo.qrc
    ../src/peviewer/components/navigation_tree_widget.cpp
    ../src/peviewer/components/navigation_tree_widget.h
)
set_target_properties(NavigationTreeDemo PROPERTIES AUTORCC ON WIN32_EXECUTABLE TRUE)
target_include_directories(NavigationTreeDemo PRIVATE "${PROJECT_SOURCE_DIR}/src/peviewer")
target_link_libraries(NavigationTreeDemo PRIVATE Qt::Widgets)

project(components LANGUAGES CXX)

add_library(${PROJECT_NAME} STATIC
    active_module_controller.cpp
    active_module_controller.h
    active_module_selector.cpp
    active_module_selector.h
    dependency_tree_delegate.cpp
    dependency_tree_delegate.h
    dependency_tree_model.cpp
    dependency_tree_model.h
    dependency_tree_view.cpp
    dependency_tree_view.h
    dependency_tree_widget.cpp
    dependency_tree_widget.h
    disassembly_table.cpp
    disassembly_table.h
    disassembly_table_delegate.cpp
    disassembly_table_delegate.h
    disassembly_table_model.cpp
    disassembly_table_model.h
    exports_widget.cpp
    exports_widget.h
    header_table_widget.cpp
    imports_widget.cpp
    imports_widget.h
    header_table_widget.h
    navigation_tree_widget.cpp
    navigation_tree_widget.h
    pe_headers_widget.cpp
    pe_headers_widget.h
    relocations_widget.cpp
    relocations_widget.h
    sections_widget.cpp
    sections_widget.h
)
set_target_properties(${PROJECT_NAME} PROPERTIES FOLDER "business")

target_link_libraries(${PROJECT_NAME}
    PUBLIC
        Qt::Widgets
        SARibbonBar::SARibbonBar
        document
        dependencies
        parse
)

target_include_directories(${PROJECT_NAME}
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/..
)

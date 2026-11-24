project(editors LANGUAGES CXX)

add_library(${PROJECT_NAME} STATIC
    pe_editor.cpp
    pe_editor.h
    dependency_tree_editor_view.cpp
    dependency_tree_editor_view.h
    exports_editor_view.cpp
    exports_editor_view.h
    headers_editor_view.cpp
    headers_editor_view.h
    imports_editor_view.cpp
    imports_editor_view.h
    relocations_editor_view.cpp
    relocations_editor_view.h
    sections_editor_view.cpp
    sections_editor_view.h
)
set_target_properties(${PROJECT_NAME} PROPERTIES FOLDER "business")

target_link_libraries(${PROJECT_NAME}
    PUBLIC
        Qt::Widgets
        SARibbonBar::SARibbonBar
        editorsupport
        components
        document
)

target_include_directories(${PROJECT_NAME}
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/..
)

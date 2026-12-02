#include "document.h"

#include <QFileInfo>
#include <utility>

#include "dependency_graph.h"
#include "editor.h"
#include "pe_module.h"
#include "pe_file_data_source.h"

Document::Document(const QString& path, FileLocatorOptions options,
                   EditorFactory editorFactory)
    : m_path(QFileInfo(path).absoluteFilePath()),
      m_dataSource(std::make_unique<PeFileDataSource>(path)),
      m_peModule(std::make_unique<PeModule>(*m_dataSource)) {
    m_peModule->parse();
    m_graph = std::make_unique<DependencyGraph>(*m_peModule, m_files, std::move(options));
    m_graph->build();
    m_activeModule = &m_graph->root();
    if (editorFactory) {
        m_editor = editorFactory(*this);
        m_editor->attachRegisteredViews();
    }
}

Document::~Document() = default;

const PeModule& Document::peModule() const { return *m_peModule; }

const DependencyGraph& Document::graph() const { return *m_graph; }

void Document::setActiveModule(const ModuleNode* module) {
    const ModuleNode* next = module ? module : &m_graph->root();
    if (next == m_activeModule) {
        return;
    }
    m_activeModule = next;
    Q_EMIT activeModuleChanged(m_activeModule);
}

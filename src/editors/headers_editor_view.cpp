#include "headers_editor_view.h"

#include <SARibbonCategory.h>

#include <QCoreApplication>

#include "components/active_module_controller.h"
#include "components/pe_headers_widget.h"
#include "dependency_graph.h"
#include "document.h"
#include "pe_editor.h"

HeadersEditorView::HeadersEditorView(PeEditor& editor) : m_editor(editor) {
    QObject::connect(&m_editor.document(), &Document::activeModuleChanged, &m_context,
                     [this](const ModuleNode*) { updateTables(); });
}

HeadersEditorView::~HeadersEditorView() { delete m_widget.data(); }

QString HeadersEditorView::id() const { return QStringLiteral("headers"); }

QString HeadersEditorView::title() const {
    return QCoreApplication::translate("HeadersEditorView", "Headers");
}

QWidget* HeadersEditorView::contentWidget() {
    if (!m_widget) {
        m_widget = new PeHeadersWidget();
        updateTables();
    }
    return m_widget;
}

void HeadersEditorView::populateRibbon(SARibbonCategory* page) {
    ActiveModuleController::instance()->addRibbonPanel(page);
}

void HeadersEditorView::activated() { updateTables(); }

void HeadersEditorView::updateTables() {
    if (!m_widget) {
        return;
    }
    const ModuleNode* module = m_editor.document().activeModule();
    const PeModule* peFile = module ? &module->pe_module() : nullptr;
    m_widget->setPeModule(peFile && peFile->isParsed() ? peFile : nullptr);
}

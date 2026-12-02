#include "imports_editor_view.h"

#include <SARibbonCategory.h>

#include <QCoreApplication>

#include "components/active_module_controller.h"
#include "components/imports_widget.h"
#include "dependency_graph.h"
#include "document.h"
#include "pe_editor.h"

ImportsEditorView::ImportsEditorView(PeEditor& editor) : m_editor(editor) {
    QObject::connect(&m_editor.document(), &Document::activeModuleChanged, &m_context,
                     [this](const ModuleNode*) { updateWidget(); });
}

ImportsEditorView::~ImportsEditorView() { delete m_widget.data(); }

QString ImportsEditorView::id() const { return QStringLiteral("imports"); }

QString ImportsEditorView::title() const {
    return QCoreApplication::translate("ImportsEditorView", "Imports");
}

QWidget* ImportsEditorView::contentWidget() {
    if (!m_widget) {
        m_widget = new ImportsWidget();
        updateWidget();
    }
    return m_widget;
}

void ImportsEditorView::populateRibbon(SARibbonCategory* page) {
    ActiveModuleController::instance()->addRibbonPanel(page);
}

void ImportsEditorView::activated() { updateWidget(); }

void ImportsEditorView::updateWidget() {
    if (!m_widget) {
        return;
    }
    const ModuleNode* module = m_editor.document().activeModule();
    m_widget->setPeModule(module ? &module->pe_module() : nullptr);
}

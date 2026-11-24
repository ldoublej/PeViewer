#include "exports_editor_view.h"

#include <SARibbonCategory.h>

#include <QCoreApplication>

#include "components/active_module_controller.h"
#include "components/exports_widget.h"
#include "dependency_graph.h"
#include "document.h"
#include "pe_editor.h"

ExportsEditorView::ExportsEditorView(PeEditor& editor) : m_editor(editor) {
    QObject::connect(&m_editor.document(), &Document::activeModuleChanged, &m_context,
                     [this](const ModuleNode*) { updateWidget(); });
}

ExportsEditorView::~ExportsEditorView() { delete m_widget.data(); }

QString ExportsEditorView::id() const { return QStringLiteral("exports"); }

QString ExportsEditorView::title() const {
    return QCoreApplication::translate("ExportsEditorView", "Exports");
}

QWidget* ExportsEditorView::contentWidget() {
    if (!m_widget) {
        m_widget = new ExportsWidget();
        updateWidget();
    }
    return m_widget;
}

void ExportsEditorView::populateRibbon(SARibbonCategory* page) {
    ActiveModuleController::instance()->addRibbonPanel(page);
}

void ExportsEditorView::activated() { updateWidget(); }

void ExportsEditorView::updateWidget() {
    if (!m_widget) {
        return;
    }
    const ModuleNode* module = m_editor.document().activeModule();
    m_widget->setPeModule(module ? &module->pe_module() : nullptr);
}

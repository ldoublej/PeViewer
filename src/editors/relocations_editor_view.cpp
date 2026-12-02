#include "relocations_editor_view.h"

#include <SARibbonCategory.h>

#include <QCoreApplication>

#include "components/active_module_controller.h"
#include "components/relocations_widget.h"
#include "dependency_graph.h"
#include "document.h"
#include "pe_editor.h"

RelocationsEditorView::RelocationsEditorView(PeEditor& editor) : m_editor(editor) {
    QObject::connect(&m_editor.document(), &Document::activeModuleChanged, &m_context,
                     [this](const ModuleNode*) { updateWidget(); });
}

RelocationsEditorView::~RelocationsEditorView() { delete m_widget.data(); }

QString RelocationsEditorView::id() const { return QStringLiteral("relocations"); }

QString RelocationsEditorView::title() const {
    return QCoreApplication::translate("RelocationsEditorView", "Relocations");
}

QWidget* RelocationsEditorView::contentWidget() {
    if (!m_widget) {
        m_widget = new RelocationsWidget();
        updateWidget();
    }
    return m_widget;
}

void RelocationsEditorView::populateRibbon(SARibbonCategory* page) {
    ActiveModuleController::instance()->addRibbonPanel(page);
}

void RelocationsEditorView::activated() { updateWidget(); }

void RelocationsEditorView::updateWidget() {
    if (!m_widget) {
        return;
    }
    const ModuleNode* module = m_editor.document().activeModule();
    m_widget->setPeModule(module ? &module->pe_module() : nullptr);
}

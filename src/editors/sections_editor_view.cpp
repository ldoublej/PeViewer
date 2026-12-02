#include "sections_editor_view.h"

#include <SARibbonCategory.h>

#include <QCoreApplication>

#include "components/active_module_controller.h"
#include "components/sections_widget.h"
#include "dependency_graph.h"
#include "document.h"
#include "pe_editor.h"

SectionsEditorView::SectionsEditorView(PeEditor& editor) : m_editor(editor) {
    QObject::connect(&m_editor.document(), &Document::activeModuleChanged, &m_context,
                     [this](const ModuleNode*) { updateTable(); });
}

SectionsEditorView::~SectionsEditorView() { delete m_widget.data(); }

QString SectionsEditorView::id() const { return QStringLiteral("sections"); }

QString SectionsEditorView::title() const {
    return QCoreApplication::translate("SectionsEditorView", "Sections");
}

QWidget* SectionsEditorView::contentWidget() {
    if (!m_widget) {
        m_widget = new SectionsWidget();
        updateTable();
    }
    return m_widget;
}

void SectionsEditorView::populateRibbon(SARibbonCategory* page) {
    ActiveModuleController::instance()->addRibbonPanel(page);
}

void SectionsEditorView::activated() { updateTable(); }

void SectionsEditorView::updateTable() {
    if (!m_widget) {
        return;
    }
    const ModuleNode* module = m_editor.document().activeModule();
    m_widget->setPeModule(module ? &module->pe_module() : nullptr);
}

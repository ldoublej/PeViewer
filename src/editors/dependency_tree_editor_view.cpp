#include "dependency_tree_editor_view.h"

#include <SARibbonCategory.h>

#include <QCoreApplication>

#include "components/active_module_controller.h"
#include "components/dependency_tree_widget.h"
#include "document.h"
#include "pe_editor.h"

DependencyTreeEditorView::DependencyTreeEditorView(PeEditor& editor) : m_editor(editor) {}

DependencyTreeEditorView::~DependencyTreeEditorView() { delete m_widget.data(); }

QString DependencyTreeEditorView::id() const { return QStringLiteral("dependency-tree"); }

QString DependencyTreeEditorView::title() const {
    return QCoreApplication::translate("DependencyTreeEditorView", "Dependency");
}

QWidget* DependencyTreeEditorView::contentWidget() {
    if (!m_widget) {
        m_widget = new DependencyTreeWidget();
        m_widget->setGraph(&m_editor.document().graph());
    }
    return m_widget;
}

void DependencyTreeEditorView::populateRibbon(SARibbonCategory* page) {
    ActiveModuleController::instance()->addRibbonPanel(page);
}

#include "headers_editor_view.h"

#include <SARibbonCategory.h>
#include <SARibbonPanel.h>

#include <QAction>
#include <QCoreApplication>
#include <QIcon>

#include "components/active_module_controller.h"
#include "components/pe_headers_widget.h"
#include "dependency_graph.h"
#include "document.h"
#include "pe_editor.h"

HeadersEditorView::HeadersEditorView(PeEditor& editor) : m_editor(editor) {
    // EditorView is not a QObject; the view owns its actions.
    m_refresh = new QAction(nullptr);
    QObject::connect(m_refresh, &QAction::triggered, m_refresh, [this] { updateTables(); });
    QObject::connect(&m_editor.document(), &Document::activeModuleChanged, m_refresh,
                     [this](const ModuleNode*) { updateTables(); });
}

HeadersEditorView::~HeadersEditorView() {
    delete m_widget.data();
    delete m_refresh;
}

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
    m_panel = page->addPanel(QCoreApplication::translate("HeadersEditorView", "View"));
    m_panel->setObjectName(QStringLiteral("headersPanel"));
    m_refresh->setIcon(QIcon(":/PeViewer/resources/icons/eye.svg"));
    m_refresh->setText(QCoreApplication::translate("HeadersEditorView", "Refresh"));
    m_panel->addLargeAction(m_refresh);
}

void HeadersEditorView::retranslateUi() {
    m_refresh->setText(QCoreApplication::translate("HeadersEditorView", "Refresh"));
    if (m_panel) {
        m_panel->setPanelName(QCoreApplication::translate("HeadersEditorView", "View"));
    }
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

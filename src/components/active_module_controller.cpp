#include "active_module_controller.h"

#include <SARibbonCategory.h>
#include <SARibbonPanel.h>

#include <QAction>
#include <QApplication>
#include <QCoreApplication>
#include <QStyle>

#include "active_module_selector.h"
#include "dependency_graph.h"
#include "document.h"
#include "document_manager.h"

ActiveModuleController* ActiveModuleController::instance() {
    static ActiveModuleController* controller =
        new ActiveModuleController(QCoreApplication::instance());
    return controller;
}

ActiveModuleController::ActiveModuleController(QObject* parent) : QObject(parent) {
    m_action = new QAction(this);
    m_action->setObjectName(QStringLiteral("selectActiveModuleAction"));
    m_action->setIcon(QIcon(":/PeViewer/resources/icons/eye.svg"));
    connect(m_action, &QAction::triggered, this, &ActiveModuleController::showSelector);
    connect(DocumentManager::instance(), &DocumentManager::documentActivated, this,
            [this](Document* document) {
                if (!m_selector || !m_selector->isVisible()) {
                    return;
                }
                if (!document) {
                    m_document = nullptr;
                    m_selector->hide();
                    return;
                }
                m_document = document;
                m_selector->setContext(document->graph(), document->activeModule());
            });
    // Destroy the top-level dialog while QApplication is still fully alive. Deleting
    // a widget from a QApplication child's destructor happens too late during shutdown.
    connect(QCoreApplication::instance(), &QCoreApplication::aboutToQuit, this, [this] {
        delete m_selector.data();
        m_selector = nullptr;
    });
    retranslateUi();
}

ActiveModuleController::~ActiveModuleController() = default;

SARibbonPanel* ActiveModuleController::addRibbonPanel(SARibbonCategory* page) {
    if (!page) {
        return nullptr;
    }
    removeDeadPanels();
    auto* panel = page->addPanel(tr("Module"));
    panel->setObjectName(QStringLiteral("activeModulePanel"));
    panel->addLargeAction(m_action);
    m_panels.append(panel);
    return panel;
}

void ActiveModuleController::retranslateUi() {
    m_action->setText(tr("Select Module..."));
    removeDeadPanels();
    for (const QPointer<SARibbonPanel>& panel : m_panels) {
        panel->setPanelName(tr("Module"));
    }
}

void ActiveModuleController::showSelector() {
    Document* document = DocumentManager::instance()->current();
    if (!document) {
        return;
    }

    if (!m_selector) {
        m_selector = new ActiveModuleSelector();
        connect(m_selector, &ActiveModuleSelector::moduleSelected, this,
                [this](const ModuleNode* module) {
                    if (m_document && DocumentManager::instance()->current() == m_document) {
                        m_document->setActiveModule(module);
                    }
                });
    }
    if (m_selector->isVisible() && m_document == document) {
        m_selector->raise();
        m_selector->activateWindow();
        return;
    }

    // bug:
    /*if (!m_selector->isVisible()) {
        QWidget* parent = QApplication::activeWindow();
        if (m_selector->parentWidget() != parent) {
            m_selector->setParent(parent);
        }
    }*/
    m_document = document;
    m_selector->setContext(document->graph(), document->activeModule());
    m_selector->show();
    m_selector->raise();
    m_selector->activateWindow();
}

void ActiveModuleController::removeDeadPanels() {
    for (int index = m_panels.size() - 1; index >= 0; --index) {
        if (!m_panels.at(index)) {
            m_panels.removeAt(index);
        }
    }
}

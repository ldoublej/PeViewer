#pragma once

#include <QObject>
#include <QPointer>
#include <QVector>

class ActiveModuleSelector;
class Document;
class QAction;
class SARibbonCategory;
class SARibbonPanel;

// Application-wide owner of the active-module action and selector dialog.
// Views add the same action through addRibbonPanel() instead of creating their own.
class ActiveModuleController : public QObject {
    Q_OBJECT

public:
    static ActiveModuleController* instance();

    QAction* action() const { return m_action; }

    // Adds a "Module" panel with the shared action to the current view page.
    SARibbonPanel* addRibbonPanel(SARibbonCategory* page);
    void retranslateUi();

private:
    explicit ActiveModuleController(QObject* parent);
    ~ActiveModuleController() override;

    void toggleSelector(bool visible);
    void showSelector();
    void hideSelector();
    void removeDeadPanels();

    QAction* m_action = nullptr;
    QPointer<ActiveModuleSelector> m_selector;
    QPointer<Document> m_document;
    QVector<QPointer<SARibbonPanel>> m_panels;
    QPoint m_lastSelectorPos;
};

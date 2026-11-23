#pragma once

#include <QDialog>

class DependencyGraph;
class DependencyTreeWidget;
class ModuleNode;
class QDialogButtonBox;
class QLabel;

// Reusable modal picker for a document's active module. The tree is the dependency
// tree; double-clicking a resolved module accepts the dialog with that module selected.
// ActiveModuleController owns the single application-wide instance.
class ActiveModuleSelector : public QDialog {
    Q_OBJECT

public:
    explicit ActiveModuleSelector(QWidget* parent = nullptr);

    // Must be called before exec(). The graph is borrowed for the dialog lifetime.
    void setContext(const DependencyGraph& graph, const ModuleNode* current);

    const ModuleNode* selectedModule() const { return m_selectedModule; }

signals:
    // Emitted as soon as a resolved module row is selected.
    void moduleSelected(const ModuleNode* module);

private:
    void updateCurrentModule(const ModuleNode& module);

    DependencyTreeWidget* m_tree = nullptr;
    QDialogButtonBox* m_buttons = nullptr;
    QLabel* m_hint = nullptr;
    QLabel* m_currentLabel = nullptr;
    const ModuleNode* m_selectedModule = nullptr;
};

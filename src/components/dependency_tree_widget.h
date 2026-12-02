#pragma once

#include <QWidget>

class DependencyGraph;
class DependencyTreeDelegate;
class DependencyTreeModel;
class DependencyTreeView;
class ModuleNode;

// Read-only tree view of a DependencyGraph. The graph is borrowed: keep it alive
// while it is set, and call clear() before destroying it.
class DependencyTreeWidget : public QWidget {
    Q_OBJECT

public:
    explicit DependencyTreeWidget(QWidget* parent = nullptr);
    ~DependencyTreeWidget() override;

    void setGraph(const DependencyGraph* graph);
    void clear();

    // Null when the current row is an unresolved edge or there is no selection.
    const ModuleNode* currentModule() const;

    // Expands the path to a resolved module, selects it and scrolls it into view.
    bool selectModule(const ModuleNode* module);

Q_SIGNALS:
    // Double-clicked on a resolved module row.
    void moduleActivated(const ModuleNode* module);
    void moduleSelectionChanged(const ModuleNode* module);

protected:
    void changeEvent(QEvent* event) override;

private:
    DependencyTreeModel* m_model = nullptr;
    DependencyTreeDelegate* m_delegate = nullptr;
    DependencyTreeView* m_view = nullptr;
};

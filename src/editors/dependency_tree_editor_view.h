#pragma once

#include <editor_view.h>

#include <QPointer>

class DependencyTreeWidget;
class PeEditor;

// 依赖树视图：一个 Ribbon 页签 + 一个中央依赖树页面。
class DependencyTreeEditorView : public EditorView {
public:
    explicit DependencyTreeEditorView(PeEditor& editor);
    ~DependencyTreeEditorView() override;

    QString id() const override;
    QString title() const override;
    QWidget* contentWidget() override;
    void populateRibbon(SARibbonCategory* page) override;

private:
    PeEditor& m_editor;
    QPointer<DependencyTreeWidget> m_widget;
};

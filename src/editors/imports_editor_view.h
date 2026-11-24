#pragma once

#include <editor_view.h>

#include <QObject>
#include <QPointer>

class ImportsWidget;
class PeEditor;

// PE 导入表视图：一个 Ribbon 页签 + 一个中央导入表页面。
class ImportsEditorView : public EditorView {
public:
    explicit ImportsEditorView(PeEditor& editor);
    ~ImportsEditorView() override;

    QString id() const override;
    QString title() const override;
    QWidget* contentWidget() override;
    void populateRibbon(SARibbonCategory* page) override;
    void activated() override;

private:
    void updateWidget();

    PeEditor& m_editor;
    QObject m_context;
    QPointer<ImportsWidget> m_widget;
};

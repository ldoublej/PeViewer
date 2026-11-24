#pragma once

#include <editor_view.h>

#include <QObject>
#include <QPointer>

class ExportsWidget;
class PeEditor;

// PE 导出表视图：一个 Ribbon 页签 + 一个中央导出表页面。
class ExportsEditorView : public EditorView {
public:
    explicit ExportsEditorView(PeEditor& editor);
    ~ExportsEditorView() override;

    QString id() const override;
    QString title() const override;
    QWidget* contentWidget() override;
    void populateRibbon(SARibbonCategory* page) override;
    void activated() override;

private:
    void updateWidget();

    PeEditor& m_editor;
    QObject m_context;
    QPointer<ExportsWidget> m_widget;
};

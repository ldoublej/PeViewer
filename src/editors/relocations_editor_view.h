#pragma once

#include <editor_view.h>

#include <QObject>
#include <QPointer>

class PeEditor;
class RelocationsWidget;

// PE 重定位视图：一个 Ribbon 页签 + 左右分栏的重定位块/条目页面。
class RelocationsEditorView : public EditorView {
public:
    explicit RelocationsEditorView(PeEditor& editor);
    ~RelocationsEditorView() override;

    QString id() const override;
    QString title() const override;
    QWidget* contentWidget() override;
    void populateRibbon(SARibbonCategory* page) override;
    void activated() override;

private:
    void updateWidget();

    PeEditor& m_editor;
    QObject m_context;
    QPointer<RelocationsWidget> m_widget;
};

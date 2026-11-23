#pragma once

#include <editor_view.h>

#include <QObject>
#include <QPointer>

class PeEditor;
class PeHeadersWidget;

// PE 头视图：一个 Ribbon 页签 + 一个中央页面，页面内是三张头表。
class HeadersEditorView : public EditorView {
public:
    explicit HeadersEditorView(PeEditor& editor);
    ~HeadersEditorView() override;

    QString id() const override;
    QString title() const override;
    QWidget* contentWidget() override;
    void populateRibbon(SARibbonCategory* page) override;
    void activated() override;

private:
    void updateTables();

    PeEditor& m_editor;
    QObject m_context;
    QPointer<PeHeadersWidget> m_widget;
};

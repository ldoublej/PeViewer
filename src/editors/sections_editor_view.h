#pragma once

#include <editor_view.h>

#include <QObject>
#include <QPointer>

class PeEditor;
class SectionsWidget;

// PE 段视图：一个 Ribbon 页签 + 一个中央段表页面。
class SectionsEditorView : public EditorView {
public:
    explicit SectionsEditorView(PeEditor& editor);
    ~SectionsEditorView() override;

    QString id() const override;
    QString title() const override;
    QWidget* contentWidget() override;
    void populateRibbon(SARibbonCategory* page) override;
    void activated() override;

private:
    void updateTable();

    PeEditor& m_editor;
    QObject m_context;
    QPointer<SectionsWidget> m_widget;
};

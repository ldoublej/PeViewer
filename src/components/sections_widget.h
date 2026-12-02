#pragma once

#include <QWidget>

class PeModule;
class QLabel;
class QTableWidget;

// Read-only table of every section in the active PE module.
class SectionsWidget : public QWidget {
    Q_OBJECT

public:
    explicit SectionsWidget(QWidget* parent = nullptr);

    // The module is borrowed and must outlive the next update or clear().
    void setPeModule(const PeModule* module);
    void clear();

    void retranslateUi();

protected:
    void changeEvent(QEvent* event) override;

private:
    void rebuild();

    const PeModule* m_module = nullptr;
    QLabel* m_title = nullptr;
    QTableWidget* m_table = nullptr;
};

#pragma once

#include <QString>
#include <QWidget>

class PeModule;
class QLabel;
class QLineEdit;
class QTableWidget;

// Read-only table of every exported function in the active PE module.
class ExportsWidget : public QWidget {
    Q_OBJECT

public:
    explicit ExportsWidget(QWidget* parent = nullptr);

    // The module is borrowed and must outlive the next update or clear().
    void setPeModule(const PeModule* module);
    void clear();

    void retranslateUi();

protected:
    void changeEvent(QEvent* event) override;

private:
    void rebuild();
    void applyFilter(const QString& text);

    const PeModule* m_module = nullptr;
    QLabel* m_title = nullptr;
    QLineEdit* m_search = nullptr;
    QTableWidget* m_table = nullptr;
    QString m_query;
};

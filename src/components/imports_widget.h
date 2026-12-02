#pragma once

#include <QString>
#include <QVector>
#include <QWidget>

class PeModule;
class QLabel;
class QLineEdit;
class QTableWidget;

// Left: imported modules. Right: functions imported from the selected module.
class ImportsWidget : public QWidget {
    Q_OBJECT

public:
    explicit ImportsWidget(QWidget* parent = nullptr);

    // The module is borrowed and must outlive the next update or clear().
    void setPeModule(const PeModule* module);
    void clear();

    void retranslateUi();

protected:
    void changeEvent(QEvent* event) override;

private:
    void rebuildModules();
    void updateFunctions();
    void applyFilter(const QString& text);

    const PeModule* m_module = nullptr;
    QLabel* m_modulesTitle = nullptr;
    QLabel* m_functionsTitle = nullptr;
    QLineEdit* m_search = nullptr;
    QTableWidget* m_modulesTable = nullptr;
    QTableWidget* m_functionsTable = nullptr;
    QVector<int> m_visibleModules;
    int m_currentModule = -1;
    QString m_query;
    bool m_updating = false;
};

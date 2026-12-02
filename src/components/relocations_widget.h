#pragma once

#include <QWidget>

class PeModule;
class QLabel;
class QTableWidget;

// Left: relocation blocks. Right: entries of the selected block.
class RelocationsWidget : public QWidget {
    Q_OBJECT

public:
    explicit RelocationsWidget(QWidget* parent = nullptr);

    // The module is borrowed and must outlive the next update or clear().
    void setPeModule(const PeModule* module);
    void clear();

    void retranslateUi();

protected:
    void changeEvent(QEvent* event) override;

private:
    void rebuildBlocks();
    void updateEntries();

    const PeModule* m_module = nullptr;
    QLabel* m_blocksTitle = nullptr;
    QLabel* m_entriesTitle = nullptr;
    QTableWidget* m_blocksTable = nullptr;
    QTableWidget* m_entriesTable = nullptr;
    int m_currentBlock = -1;
    bool m_updating = false;
};

#pragma once

#include <QTableView>

#include "disassembly_table_model.h"

class DisassemblyTableDelegate;

// Read-only disassembly listing. The table owns its model; callers provide already
// formatted lines and can move the navigation highlight without touching the engine.
class DisassemblyTable : public QTableView {
    Q_OBJECT

public:
    explicit DisassemblyTable(QWidget* parent = nullptr);

    void setLines(QVector<DisassemblyLine> lines);
    void setAddressMode(DisassemblyTableModel::AddressMode mode);
    DisassemblyTableModel::AddressMode addressMode() const;
    void setImageBase(quint64 imageBase);

    void setHighlightedRow(int row);
    int highlightedRow() const;
    void scrollToLine(int row);
    void setColumnVisible(int column, bool visible);

    DisassemblyTableModel* disassemblyModel() const { return m_model; }

private:
    DisassemblyTableModel* m_model = nullptr;
    DisassemblyTableDelegate* m_delegate = nullptr;
};

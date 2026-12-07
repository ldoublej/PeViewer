#pragma once

#include <QStyledItemDelegate>

// Draws the disassembly table cells: row backgrounds, selection/highlight states,
// address gutter markers and instruction syntax coloring.
class DisassemblyTableDelegate : public QStyledItemDelegate {
    Q_OBJECT

public:
    explicit DisassemblyTableDelegate(QObject* parent = nullptr);

    void paint(QPainter* painter, const QStyleOptionViewItem& option,
               const QModelIndex& index) const override;
    QSize sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const override;
};

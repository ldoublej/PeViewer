#include "disassembly_table.h"

#include "disassembly_table_delegate.h"

#include <QAbstractItemView>
#include <QFontDatabase>
#include <QHeaderView>
#include <utility>

namespace {
constexpr int kRowHeight = 24;
constexpr int kRvaAddressWidth = 120;
constexpr int kVaAddressWidth = 180;
constexpr int kBytesWidth = 260;
constexpr int kCommentWidth = 220;
}  // namespace

DisassemblyTable::DisassemblyTable(QWidget* parent)
    : QTableView(parent),
      m_model(new DisassemblyTableModel(this)),
      m_delegate(new DisassemblyTableDelegate(this)) {
    setObjectName(QStringLiteral("disassemblyTable"));
    setModel(m_model);
    setItemDelegate(m_delegate);

    setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    setFrameShape(QFrame::NoFrame);
    setShowGrid(false);
    setWordWrap(false);
    setTextElideMode(Qt::ElideRight);
    setSortingEnabled(false);
    setSelectionBehavior(QAbstractItemView::SelectRows);
    setSelectionMode(QAbstractItemView::SingleSelection);
    setEditTriggers(QAbstractItemView::NoEditTriggers);
    setVerticalScrollMode(QAbstractItemView::ScrollPerItem);
    setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
    setCornerButtonEnabled(false);

    verticalHeader()->setVisible(false);
    verticalHeader()->setMinimumSectionSize(kRowHeight);
    verticalHeader()->setDefaultSectionSize(kRowHeight);
    verticalHeader()->setSectionResizeMode(QHeaderView::Fixed);

    QHeaderView* header = horizontalHeader();
    header->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    header->setHighlightSections(false);
    header->setSectionsMovable(false);
    header->setStretchLastSection(false);
    header->setMinimumSectionSize(48);
    header->setStyleSheet(
        QStringLiteral("QHeaderView::section {"
                       " border: none;"
                       " border-bottom: 1px solid palette(mid);"
                       " border-right: 1px solid palette(mid);"
                       " padding: 2px 6px;"
                       "}"
                       "QHeaderView::section:last {"
                       " border-right: none;"
                       "}"));

    setColumnWidth(DisassemblyTableModel::AddressColumn, kRvaAddressWidth);
    setColumnWidth(DisassemblyTableModel::BytesColumn, kBytesWidth);
    setColumnWidth(DisassemblyTableModel::CommentColumn, kCommentWidth);
    header->setSectionResizeMode(DisassemblyTableModel::InstructionColumn,
                                 QHeaderView::Stretch);
}

void DisassemblyTable::setLines(QVector<DisassemblyLine> lines) {
    m_model->setLines(std::move(lines));
    clearSelection();
    setCurrentIndex(QModelIndex());
}

void DisassemblyTable::setAddressMode(DisassemblyTableModel::AddressMode mode) {
    m_model->setAddressMode(mode);
    setColumnWidth(DisassemblyTableModel::AddressColumn,
                   mode == DisassemblyTableModel::AddressMode::Rva ? kRvaAddressWidth
                                                                  : kVaAddressWidth);
}

DisassemblyTableModel::AddressMode DisassemblyTable::addressMode() const {
    return m_model->addressMode();
}

void DisassemblyTable::setImageBase(quint64 imageBase) { m_model->setImageBase(imageBase); }

void DisassemblyTable::setHighlightedRow(int row) { m_model->setHighlightedRow(row); }

int DisassemblyTable::highlightedRow() const { return m_model->highlightedRow(); }

void DisassemblyTable::scrollToLine(int row) {
    if (row < 0 || row >= m_model->rowCount()) {
        return;
    }
    scrollTo(m_model->index(row, 0), QAbstractItemView::PositionAtCenter);
}

void DisassemblyTable::setColumnVisible(int column, bool visible) {
    if (column < 0 || column >= DisassemblyTableModel::ColumnCount) {
        return;
    }
    setColumnHidden(column, !visible);
}

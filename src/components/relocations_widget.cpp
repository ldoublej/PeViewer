#include "relocations_widget.h"

#include <QAbstractItemView>
#include <QCoreApplication>
#include <QEvent>
#include <QFont>
#include <QFontDatabase>
#include <QHeaderView>
#include <QLabel>
#include <QPalette>
#include <QScrollBar>
#include <QSplitter>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>

#include "pe_module.h"
#include "relocations.h"

namespace {
enum BlockColumn : quint8 { PageRvaColumn, BlockSizeColumn, BlockEntriesColumn, BlockColumnCount };
enum EntryColumn : quint8 { TypeColumn, OffsetColumn, RvaColumn, EntryColumnCount };

QString hexValue(quint64 value, int digits) {
    return QStringLiteral("0x") +
           QString::number(value, 16).toUpper().rightJustified(digits, QLatin1Char('0'));
}

QFont monospaceFont() { return QFontDatabase::systemFont(QFontDatabase::FixedFont); }

QTableWidgetItem* makeItem(const QString& text, const QFont& font = QFont()) {
    auto* item = new QTableWidgetItem(text);
    item->setFlags(Qt::ItemIsSelectable | Qt::ItemIsEnabled);
    item->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    item->setToolTip(text);
    if (!font.family().isEmpty()) {
        item->setFont(font);
    }
    return item;
}

QString relocationTypeName(quint16 type) {
    switch (type) {
        case IMAGE_REL_BASED_ABSOLUTE:
            return QStringLiteral("IMAGE_REL_BASED_ABSOLUTE");
        case IMAGE_REL_BASED_HIGH:
            return QStringLiteral("IMAGE_REL_BASED_HIGH");
        case IMAGE_REL_BASED_LOW:
            return QStringLiteral("IMAGE_REL_BASED_LOW");
        case IMAGE_REL_BASED_HIGHLOW:
            return QStringLiteral("IMAGE_REL_BASED_HIGHLOW");
        case IMAGE_REL_BASED_HIGHADJ:
            return QStringLiteral("IMAGE_REL_BASED_HIGHADJ");
        case IMAGE_REL_BASED_MACHINE_SPECIFIC_5:
            return QStringLiteral("IMAGE_REL_BASED_MACHINE_SPECIFIC_5");
        case IMAGE_REL_BASED_RESERVED:
            return QStringLiteral("IMAGE_REL_BASED_RESERVED");
        case IMAGE_REL_BASED_MACHINE_SPECIFIC_7:
            return QStringLiteral("IMAGE_REL_BASED_MACHINE_SPECIFIC_7");
        case IMAGE_REL_BASED_MACHINE_SPECIFIC_8:
            return QStringLiteral("IMAGE_REL_BASED_MACHINE_SPECIFIC_8");
        case IMAGE_REL_BASED_MACHINE_SPECIFIC_9:
            return QStringLiteral("IMAGE_REL_BASED_MACHINE_SPECIFIC_9");
        case IMAGE_REL_BASED_DIR64:
            return QStringLiteral("IMAGE_REL_BASED_DIR64");
        default:
            return QStringLiteral("IMAGE_REL_BASED_UNKNOWN");
    }
}

void keepSelectionVisibleWithoutFocus(QTableWidget* table) {
    QPalette palette = table->palette();
    palette.setColor(QPalette::Inactive, QPalette::Highlight,
                     palette.color(QPalette::Active, QPalette::Highlight));
    palette.setColor(QPalette::Inactive, QPalette::HighlightedText,
                     palette.color(QPalette::Active, QPalette::HighlightedText));
    table->setPalette(palette);
}

void configureTable(QTableWidget* table) {
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setAlternatingRowColors(true);
    table->setWordWrap(false);
    table->setTextElideMode(Qt::ElideRight);
    table->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    table->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
    table->verticalHeader()->setVisible(false);
    table->verticalHeader()->setDefaultSectionSize(24);

    QHeaderView* header = table->horizontalHeader();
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
}

QLabel* makeTitle(QWidget* parent, const QString& objectName) {
    auto* label = new QLabel(parent);
    QFont font = label->font();
    font.setBold(true);
    font.setPointSize(font.pointSize() + 2);
    label->setFont(font);
    label->setObjectName(objectName);
    return label;
}
}  // namespace

RelocationsWidget::RelocationsWidget(QWidget* parent) : QWidget(parent) {
    setObjectName(QStringLiteral("relocationsWidget"));

    m_blocksTitle = makeTitle(this, QStringLiteral("relocationBlocksTitle"));
    m_entriesTitle = makeTitle(this, QStringLiteral("relocationEntriesTitle"));
    m_blocksTable = new QTableWidget(0, BlockColumnCount, this);
    m_blocksTable->setObjectName(QStringLiteral("relocationBlocksTable"));
    m_entriesTable = new QTableWidget(0, EntryColumnCount, this);
    m_entriesTable->setObjectName(QStringLiteral("relocationEntriesTable"));

    configureTable(m_blocksTable);
    configureTable(m_entriesTable);
    // Clicking the entries table must not visually clear the selected block.
    keepSelectionVisibleWithoutFocus(m_blocksTable);
    m_blocksTable->horizontalHeader()->setSectionResizeMode(BlockEntriesColumn,
                                                            QHeaderView::Stretch);
    m_blocksTable->setColumnWidth(PageRvaColumn, 120);
    m_blocksTable->setColumnWidth(BlockSizeColumn, 110);
    m_entriesTable->horizontalHeader()->setSectionResizeMode(TypeColumn, QHeaderView::Stretch);
    m_entriesTable->setColumnWidth(OffsetColumn, 90);
    m_entriesTable->setColumnWidth(RvaColumn, 120);

    auto* splitter = new QSplitter(Qt::Horizontal, this);
    auto* blocksPage = new QWidget(splitter);
    auto* blocksLayout = new QVBoxLayout(blocksPage);
    blocksLayout->setContentsMargins(0, 0, 0, 0);
    blocksLayout->setSpacing(4);
    blocksLayout->addWidget(m_blocksTitle);
    blocksLayout->addWidget(m_blocksTable);

    auto* entriesPage = new QWidget(splitter);
    auto* entriesLayout = new QVBoxLayout(entriesPage);
    entriesLayout->setContentsMargins(0, 0, 0, 0);
    entriesLayout->setSpacing(4);
    entriesLayout->addWidget(m_entriesTitle);
    entriesLayout->addWidget(m_entriesTable);

    splitter->addWidget(blocksPage);
    splitter->addWidget(entriesPage);
    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 2);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(12, 12, 12, 12);
    layout->addWidget(splitter);

    connect(m_blocksTable, &QTableWidget::currentCellChanged, this,
            [this](int currentRow, int, int, int) {
                if (m_updating) {
                    return;
                }
                m_currentBlock = currentRow;
                updateEntries();
            });

    retranslateUi();
}

void RelocationsWidget::setPeModule(const PeModule* module) {
    m_module = module;
    m_currentBlock = module ? 0 : -1;
    rebuildBlocks();
}

void RelocationsWidget::clear() { setPeModule(nullptr); }

void RelocationsWidget::retranslateUi() {
    m_blocksTitle->setText(QCoreApplication::translate("RelocationsWidget", "Blocks"));
    m_entriesTitle->setText(QCoreApplication::translate("RelocationsWidget", "Entries"));
    m_blocksTable->setHorizontalHeaderLabels(
        {QCoreApplication::translate("RelocationsWidget", "Page RVA"),
         QCoreApplication::translate("RelocationsWidget", "Size"),
         QCoreApplication::translate("RelocationsWidget", "Entries")});
    m_entriesTable->setHorizontalHeaderLabels(
        {QCoreApplication::translate("RelocationsWidget", "Type"),
         QCoreApplication::translate("RelocationsWidget", "Offset"),
         QCoreApplication::translate("RelocationsWidget", "RVA")});
    rebuildBlocks();
}

void RelocationsWidget::changeEvent(QEvent* event) {
    QWidget::changeEvent(event);
    if (event->type() == QEvent::LanguageChange) {
        retranslateUi();
    }
}

void RelocationsWidget::rebuildBlocks() {
    const int previousBlock = m_currentBlock;
    const int scrollValue = m_blocksTable->verticalScrollBar()->value();
    const QFont mono = monospaceFont();

    m_updating = true;
    m_blocksTable->setUpdatesEnabled(false);
    m_blocksTable->clearContents();

    if (!m_module) {
        m_blocksTable->setRowCount(0);
        m_currentBlock = -1;
    } else {
        const std::vector<RelocationBlock>& blocks = m_module->relocations().blocks();
        m_blocksTable->setRowCount(static_cast<int>(blocks.size()));
        for (int row = 0; row < static_cast<int>(blocks.size()); ++row) {
            const RelocationBlock& block = blocks[static_cast<std::size_t>(row)];
            m_blocksTable->setItem(row, PageRvaColumn,
                                   makeItem(hexValue(block.virtualAddress(), 8), mono));
            m_blocksTable->setItem(row, BlockSizeColumn,
                                   makeItem(hexValue(block.sizeOfBlock(), 8), mono));
            m_blocksTable->setItem(
                row, BlockEntriesColumn,
                makeItem(QString::number(static_cast<qulonglong>(block.entries().size())), mono));
        }
        if (previousBlock >= 0 && previousBlock < m_blocksTable->rowCount()) {
            m_currentBlock = previousBlock;
        } else {
            m_currentBlock = m_blocksTable->rowCount() > 0 ? 0 : -1;
        }
        if (m_currentBlock >= 0) {
            m_blocksTable->selectRow(m_currentBlock);
        }
    }

    m_blocksTable->setUpdatesEnabled(true);
    m_updating = false;
    m_blocksTable->verticalScrollBar()->setValue(
        qMin(scrollValue, m_blocksTable->verticalScrollBar()->maximum()));
    updateEntries();
}

void RelocationsWidget::updateEntries() {
    const int scrollValue = m_entriesTable->verticalScrollBar()->value();
    const QFont mono = monospaceFont();

    m_entriesTable->setUpdatesEnabled(false);
    m_entriesTable->clearContents();

    if (!m_module || m_currentBlock < 0) {
        m_entriesTable->setRowCount(0);
        m_entriesTable->setUpdatesEnabled(true);
        return;
    }
    const std::vector<RelocationBlock>& blocks = m_module->relocations().blocks();
    if (m_currentBlock >= static_cast<int>(blocks.size())) {
        m_entriesTable->setRowCount(0);
        m_entriesTable->setUpdatesEnabled(true);
        return;
    }

    const std::vector<RelocationEntry>& entries =
        blocks[static_cast<std::size_t>(m_currentBlock)].entries();
    m_entriesTable->setRowCount(static_cast<int>(entries.size()));
    for (int row = 0; row < static_cast<int>(entries.size()); ++row) {
        const RelocationEntry& entry = entries[static_cast<std::size_t>(row)];
        m_entriesTable->setItem(
            row, TypeColumn,
            makeItem(
                QStringLiteral("%1(%2)").arg(relocationTypeName(entry.type())).arg(entry.type())));
        m_entriesTable->setItem(row, OffsetColumn, makeItem(hexValue(entry.offset(), 4), mono));
        m_entriesTable->setItem(row, RvaColumn, makeItem(hexValue(entry.rva(), 8), mono));
    }

    m_entriesTable->setUpdatesEnabled(true);
    m_entriesTable->verticalScrollBar()->setValue(
        qMin(scrollValue, m_entriesTable->verticalScrollBar()->maximum()));
}

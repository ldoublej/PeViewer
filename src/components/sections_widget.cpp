#include "sections_widget.h"

#include <QAbstractItemView>
#include <QCoreApplication>
#include <QEvent>
#include <QFont>
#include <QFontDatabase>
#include <QHeaderView>
#include <QLabel>
#include <QScrollBar>
#include <QStringList>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>

#include "pe_module.h"
#include "sections.h"

namespace {
enum Column : quint8 {
    NameColumn,
    VirtualAddressColumn,
    VirtualSizeColumn,
    RawOffsetColumn,
    RawSizeColumn,
    CharacteristicsColumn,
    FlagsColumn,
    ColumnCount
};

QString translate(const char* text) { return QCoreApplication::translate("SectionsWidget", text); }

QString hexValue(quint64 value) {
    return QStringLiteral("0x") +
           QString::number(value, 16).toUpper().rightJustified(8, QLatin1Char('0'));
}

QString sectionFlags(quint32 flags) {
    QStringList names;
    const auto add = [&](quint32 mask, const char* text) {
        if ((flags & mask) != 0) {
            names.append(translate(text));
        }
    };
    add(IMAGE_SCN_CNT_CODE, QT_TRANSLATE_NOOP("SectionsWidget", "Code"));
    add(IMAGE_SCN_CNT_INITIALIZED_DATA, QT_TRANSLATE_NOOP("SectionsWidget", "Initialized data"));
    add(IMAGE_SCN_CNT_UNINITIALIZED_DATA,
        QT_TRANSLATE_NOOP("SectionsWidget", "Uninitialized data"));
    add(IMAGE_SCN_LNK_INFO, QT_TRANSLATE_NOOP("SectionsWidget", "Link information"));
    add(IMAGE_SCN_LNK_REMOVE, QT_TRANSLATE_NOOP("SectionsWidget", "Link remove"));
    add(IMAGE_SCN_LNK_COMDAT, QT_TRANSLATE_NOOP("SectionsWidget", "COMDAT"));
    add(IMAGE_SCN_MEM_DISCARDABLE, QT_TRANSLATE_NOOP("SectionsWidget", "Discardable"));
    add(IMAGE_SCN_MEM_NOT_CACHED, QT_TRANSLATE_NOOP("SectionsWidget", "Not cached"));
    add(IMAGE_SCN_MEM_NOT_PAGED, QT_TRANSLATE_NOOP("SectionsWidget", "Not paged"));
    add(IMAGE_SCN_MEM_SHARED, QT_TRANSLATE_NOOP("SectionsWidget", "Shared"));
    add(IMAGE_SCN_MEM_EXECUTE, QT_TRANSLATE_NOOP("SectionsWidget", "Execute"));
    add(IMAGE_SCN_MEM_READ, QT_TRANSLATE_NOOP("SectionsWidget", "Read"));
    add(IMAGE_SCN_MEM_WRITE, QT_TRANSLATE_NOOP("SectionsWidget", "Write"));
    return names.isEmpty() ? QCoreApplication::translate("SectionsWidget", "None")
                           : names.join(QStringLiteral(" · "));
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
}  // namespace

SectionsWidget::SectionsWidget(QWidget* parent)
    : QWidget(parent), m_title(new QLabel(this)), m_table(new QTableWidget(0, ColumnCount, this)) {
    setObjectName(QStringLiteral("sectionsWidget"));

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(12, 12, 12, 12);
    layout->setSpacing(6);
    layout->addWidget(m_title);
    layout->addWidget(m_table, 1);

    QFont titleFont = m_title->font();
    titleFont.setBold(true);
    titleFont.setPointSize(titleFont.pointSize() + 2);
    m_title->setFont(titleFont);
    m_title->setObjectName(QStringLiteral("sectionsTitle"));

    m_table->setObjectName(QStringLiteral("sectionsTable"));
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setAlternatingRowColors(true);
    m_table->setWordWrap(false);
    m_table->setTextElideMode(Qt::ElideRight);
    m_table->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_table->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_table->verticalHeader()->setVisible(false);
    m_table->verticalHeader()->setDefaultSectionSize(24);

    QHeaderView* header = m_table->horizontalHeader();
    header->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    header->setHighlightSections(false);
    header->setSectionsMovable(false);
    header->setStretchLastSection(false);
    header->setMinimumSectionSize(48);
    for (int column = NameColumn; column < FlagsColumn; ++column) {
        header->setSectionResizeMode(column, QHeaderView::Interactive);
    }
    header->setSectionResizeMode(FlagsColumn, QHeaderView::Stretch);
    m_table->setColumnWidth(NameColumn, 160);
    m_table->setColumnWidth(VirtualAddressColumn, 110);
    m_table->setColumnWidth(VirtualSizeColumn, 110);
    m_table->setColumnWidth(RawOffsetColumn, 110);
    m_table->setColumnWidth(RawSizeColumn, 110);
    m_table->setColumnWidth(CharacteristicsColumn, 130);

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

    retranslateUi();
}

void SectionsWidget::setPeModule(const PeModule* module) {
    m_module = module;
    rebuild();
}

void SectionsWidget::clear() { setPeModule(nullptr); }

void SectionsWidget::retranslateUi() {
    m_title->setText(QCoreApplication::translate("SectionsWidget", "Sections"));
    m_table->setHorizontalHeaderLabels(
        {QCoreApplication::translate("SectionsWidget", "Name"),
         QCoreApplication::translate("SectionsWidget", "Virtual Address"),
         QCoreApplication::translate("SectionsWidget", "Virtual Size"),
         QCoreApplication::translate("SectionsWidget", "Raw Offset"),
         QCoreApplication::translate("SectionsWidget", "Raw Size"),
         QCoreApplication::translate("SectionsWidget", "Characteristics"),
         QCoreApplication::translate("SectionsWidget", "Flags")});
    rebuild();
}

void SectionsWidget::changeEvent(QEvent* event) {
    QWidget::changeEvent(event);
    if (event->type() == QEvent::LanguageChange) {
        retranslateUi();
    }
}

void SectionsWidget::rebuild() {
    const int scrollValue = m_table->verticalScrollBar()->value();
    const int selectedRow = m_table->currentRow();
    const QFont mono = monospaceFont();

    m_table->setUpdatesEnabled(false);
    m_table->clearContents();
    if (!m_module) {
        m_table->setRowCount(0);
        m_table->setUpdatesEnabled(true);
        return;
    }

    const std::vector<const Section*>& sections = m_module->sections().items();
    m_table->setRowCount(static_cast<int>(sections.size()));
    for (int row = 0; row < static_cast<int>(sections.size()); ++row) {
        const Section& section = *sections[static_cast<std::size_t>(row)];
        m_table->setItem(row, NameColumn, makeItem(section.name(), mono));
        m_table->setItem(row, VirtualAddressColumn,
                         makeItem(hexValue(section.virtualAddress()), mono));
        m_table->setItem(row, VirtualSizeColumn, makeItem(hexValue(section.virtualSize()), mono));
        m_table->setItem(row, RawOffsetColumn, makeItem(hexValue(section.rawOffset()), mono));
        m_table->setItem(row, RawSizeColumn, makeItem(hexValue(section.rawSize()), mono));
        m_table->setItem(row, CharacteristicsColumn,
                         makeItem(hexValue(section.characteristics()), mono));
        m_table->setItem(row, FlagsColumn, makeItem(sectionFlags(section.characteristics())));
    }
    m_table->setUpdatesEnabled(true);

    if (selectedRow >= 0 && selectedRow < m_table->rowCount()) {
        m_table->selectRow(selectedRow);
    }
    m_table->verticalScrollBar()->setValue(
        qMin(scrollValue, m_table->verticalScrollBar()->maximum()));
}

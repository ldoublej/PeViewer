#include "exports_widget.h"

#include <QAbstractItemView>
#include <QCoreApplication>
#include <QEvent>
#include <QFont>
#include <QFontDatabase>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QScrollBar>
#include <QStringList>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>
#include <cstddef>

#include "exports.h"
#include "pe_module.h"

namespace {
enum Column : quint8 { NameColumn, OrdinalColumn, RvaColumn, ForwarderColumn, ColumnCount };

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

bool matches(const QString& text, const QString& query) {
    return query.isEmpty() || text.contains(query, Qt::CaseInsensitive);
}
}  // namespace

ExportsWidget::ExportsWidget(QWidget* parent)
    : QWidget(parent), m_title(new QLabel(this)), m_table(new QTableWidget(0, ColumnCount, this)) {
    setObjectName(QStringLiteral("exportsWidget"));

    m_search = new QLineEdit(this);
    m_search->setObjectName(QStringLiteral("exportsSearch"));
    m_search->setClearButtonEnabled(true);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(12, 12, 12, 12);
    layout->setSpacing(6);
    layout->addWidget(m_title);
    layout->addWidget(m_search);
    layout->addWidget(m_table, 1);

    connect(m_search, &QLineEdit::textChanged, this, &ExportsWidget::applyFilter);

    QFont titleFont = m_title->font();
    titleFont.setBold(true);
    titleFont.setPointSize(titleFont.pointSize() + 2);
    m_title->setFont(titleFont);
    m_title->setObjectName(QStringLiteral("exportsTitle"));

    m_table->setObjectName(QStringLiteral("exportsTable"));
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
    header->setSectionResizeMode(NameColumn, QHeaderView::Stretch);
    header->setSectionResizeMode(ForwarderColumn, QHeaderView::Stretch);
    m_table->setColumnWidth(OrdinalColumn, 80);
    m_table->setColumnWidth(RvaColumn, 120);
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

void ExportsWidget::setPeModule(const PeModule* module) {
    m_module = module;
    rebuild();
}

void ExportsWidget::clear() { setPeModule(nullptr); }

void ExportsWidget::retranslateUi() {
    m_title->setText(QCoreApplication::translate("ExportsWidget", "Exports"));
    m_search->setPlaceholderText(QCoreApplication::translate("ExportsWidget", "Search exports..."));
    m_table->setHorizontalHeaderLabels({QCoreApplication::translate("ExportsWidget", "Name"),
                                        QCoreApplication::translate("ExportsWidget", "Ordinal"),
                                        QCoreApplication::translate("ExportsWidget", "RVA"),
                                        QCoreApplication::translate("ExportsWidget", "Forwarder")});
    rebuild();
}

void ExportsWidget::changeEvent(QEvent* event) {
    QWidget::changeEvent(event);
    if (event->type() == QEvent::LanguageChange) {
        retranslateUi();
    }
}

void ExportsWidget::applyFilter(const QString& text) {
    m_query = text.trimmed();
    rebuild();
}

void ExportsWidget::rebuild() {
    const int scrollValue = m_table->verticalScrollBar()->value();
    const QFont mono = monospaceFont();
    std::vector<std::pair<const ExportEntry*, QString>> exports;

    if (m_module && m_module->exports()) {
        for (const ExportEntry& entry : m_module->exports()->entries()) {
            if (entry.kind() == ExportEntry::Kind::Empty) {
                continue;
            }
            const QString name = entry.names().isEmpty()
                                     ? QStringLiteral("#%1").arg(entry.ordinal())
                                     : entry.names().join(QStringLiteral(", "));
            if (matches(name, m_query) || matches(QString::number(entry.ordinal()), m_query) ||
                matches(entry.forwarder(), m_query)) {
                exports.emplace_back(&entry, name);
            }
        }
    }

    m_table->setUpdatesEnabled(false);
    m_table->clearContents();
    m_table->setRowCount(static_cast<int>(exports.size()));
    for (int row = 0; row < static_cast<int>(exports.size()); ++row) {
        const ExportEntry& entry = *exports[static_cast<std::size_t>(row)].first;
        m_table->setItem(row, NameColumn,
                         makeItem(exports[static_cast<std::size_t>(row)].second, mono));
        m_table->setItem(row, OrdinalColumn, makeItem(QString::number(entry.ordinal()), mono));
        m_table->setItem(row, RvaColumn, makeItem(hexValue(entry.rva(), 8), mono));
        m_table->setItem(row, ForwarderColumn, makeItem(entry.forwarder()));
    }
    m_table->setUpdatesEnabled(true);
    m_table->verticalScrollBar()->setValue(
        qMin(scrollValue, m_table->verticalScrollBar()->maximum()));
}

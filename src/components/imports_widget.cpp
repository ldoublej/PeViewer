#include "imports_widget.h"

#include <QAbstractItemView>
#include <QCoreApplication>
#include <QEvent>
#include <QFont>
#include <QFontDatabase>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPalette>
#include <QScrollBar>
#include <QSplitter>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>
#include <cstddef>

#include "imports.h"
#include "pe_module.h"

namespace {
enum ModuleColumn : quint8 {
    ModuleNameColumn,
    ModuleEntriesColumn,
    ModuleIatRvaColumn,
    ModuleColumnCount
};
enum FunctionColumn : quint8 {
    FunctionNameColumn,
    FunctionHintColumn,
    FunctionOrdinalColumn,
    FunctionIatRvaColumn,
    FunctionColumnCount
};

QString hexValue(quint64 value, int digits) {
    return QStringLiteral("0x") +
           QString::number(value, 16).toUpper().rightJustified(digits, QLatin1Char('0'));
}

bool matches(const QString& text, const QString& query) {
    return query.isEmpty() || text.contains(query, Qt::CaseInsensitive);
}

QString functionText(const ImportEntry& entry) {
    return entry.kind() == ImportEntry::Kind::Ordinal ? QStringLiteral("#%1").arg(entry.ordinal())
                                                      : entry.name();
}

bool entryMatches(const ImportEntry& entry, const QString& query) {
    return matches(functionText(entry), query) ||
           (entry.kind() == ImportEntry::Kind::Ordinal &&
            matches(QString::number(entry.ordinal()), query));
}

std::size_t visibleEntryCount(const ImportModule& module, const QString& query) {
    if (matches(module.dllName(), query)) {
        return module.entries().size();
    }
    std::size_t count = 0;
    for (const ImportEntry& entry : module.entries()) {
        if (entryMatches(entry, query)) {
            ++count;
        }
    }
    return count;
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

void keepSelectionVisibleWithoutFocus(QTableWidget* table) {
    QPalette palette = table->palette();
    palette.setColor(QPalette::Inactive, QPalette::Highlight,
                     palette.color(QPalette::Active, QPalette::Highlight));
    palette.setColor(QPalette::Inactive, QPalette::HighlightedText,
                     palette.color(QPalette::Active, QPalette::HighlightedText));
    table->setPalette(palette);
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

ImportsWidget::ImportsWidget(QWidget* parent) : QWidget(parent) {
    setObjectName(QStringLiteral("importsWidget"));

    m_modulesTitle = makeTitle(this, QStringLiteral("importModulesTitle"));
    m_functionsTitle = makeTitle(this, QStringLiteral("importFunctionsTitle"));
    m_search = new QLineEdit(this);
    m_search->setObjectName(QStringLiteral("importsSearch"));
    m_search->setClearButtonEnabled(true);
    m_modulesTable = new QTableWidget(0, ModuleColumnCount, this);
    m_modulesTable->setObjectName(QStringLiteral("importModulesTable"));
    m_functionsTable = new QTableWidget(0, FunctionColumnCount, this);
    m_functionsTable->setObjectName(QStringLiteral("importFunctionsTable"));

    configureTable(m_modulesTable);
    configureTable(m_functionsTable);
    keepSelectionVisibleWithoutFocus(m_modulesTable);

    m_modulesTable->horizontalHeader()->setSectionResizeMode(ModuleNameColumn,
                                                             QHeaderView::Stretch);
    m_modulesTable->setColumnWidth(ModuleEntriesColumn, 80);
    m_modulesTable->setColumnWidth(ModuleIatRvaColumn, 110);
    m_functionsTable->horizontalHeader()->setSectionResizeMode(FunctionNameColumn,
                                                               QHeaderView::Stretch);
    m_functionsTable->setColumnWidth(FunctionHintColumn, 80);
    m_functionsTable->setColumnWidth(FunctionOrdinalColumn, 80);
    m_functionsTable->setColumnWidth(FunctionIatRvaColumn, 110);

    auto* splitter = new QSplitter(Qt::Horizontal, this);
    auto* modulesPage = new QWidget(splitter);
    auto* modulesLayout = new QVBoxLayout(modulesPage);
    modulesLayout->setContentsMargins(0, 0, 0, 0);
    modulesLayout->setSpacing(4);
    modulesLayout->addWidget(m_modulesTitle);
    modulesLayout->addWidget(m_modulesTable);

    auto* functionsPage = new QWidget(splitter);
    auto* functionsLayout = new QVBoxLayout(functionsPage);
    functionsLayout->setContentsMargins(0, 0, 0, 0);
    functionsLayout->setSpacing(4);
    functionsLayout->addWidget(m_functionsTitle);
    functionsLayout->addWidget(m_search);
    functionsLayout->addWidget(m_functionsTable);

    splitter->addWidget(modulesPage);
    splitter->addWidget(functionsPage);
    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 2);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(12, 12, 12, 12);
    layout->addWidget(splitter);

    connect(m_search, &QLineEdit::textChanged, this, &ImportsWidget::applyFilter);
    connect(m_modulesTable, &QTableWidget::currentCellChanged, this,
            [this](int currentRow, int, int, int) {
                if (m_updating) {
                    return;
                }
                m_currentModule = m_visibleModules.value(currentRow, -1);
                updateFunctions();
            });

    retranslateUi();
}

void ImportsWidget::setPeModule(const PeModule* module) {
    m_module = module;
    m_currentModule = module ? 0 : -1;
    rebuildModules();
}

void ImportsWidget::clear() { setPeModule(nullptr); }

void ImportsWidget::retranslateUi() {
    m_modulesTitle->setText(QCoreApplication::translate("ImportsWidget", "Modules"));
    m_functionsTitle->setText(QCoreApplication::translate("ImportsWidget", "Functions"));
    m_search->setPlaceholderText(QCoreApplication::translate("ImportsWidget", "Search imports..."));
    m_modulesTable->setHorizontalHeaderLabels(
        {QCoreApplication::translate("ImportsWidget", "Module"),
         QCoreApplication::translate("ImportsWidget", "Entries"),
         QCoreApplication::translate("ImportsWidget", "IAT RVA")});
    m_functionsTable->setHorizontalHeaderLabels(
        {QCoreApplication::translate("ImportsWidget", "Function"),
         QCoreApplication::translate("ImportsWidget", "Hint"),
         QCoreApplication::translate("ImportsWidget", "Ordinal"),
         QCoreApplication::translate("ImportsWidget", "IAT RVA")});
    rebuildModules();
}

void ImportsWidget::changeEvent(QEvent* event) {
    QWidget::changeEvent(event);
    if (event->type() == QEvent::LanguageChange) {
        retranslateUi();
    }
}

void ImportsWidget::applyFilter(const QString& text) {
    m_query = text.trimmed();
    rebuildModules();
}

void ImportsWidget::rebuildModules() {
    const int previousModule = m_currentModule;
    const int scrollValue = m_modulesTable->verticalScrollBar()->value();
    const QFont mono = monospaceFont();

    m_updating = true;
    m_modulesTable->setUpdatesEnabled(false);
    m_modulesTable->clearContents();
    m_modulesTable->setRowCount(0);
    m_visibleModules.clear();

    if (m_module) {
        const std::vector<ImportModule>& modules = m_module->imports();
        for (int index = 0; index < static_cast<int>(modules.size()); ++index) {
            const ImportModule& module = modules[static_cast<std::size_t>(index)];
            const std::size_t visibleEntries = visibleEntryCount(module, m_query);
            if (visibleEntries == 0 && !matches(module.dllName(), m_query)) {
                continue;
            }
            const int row = m_modulesTable->rowCount();
            m_modulesTable->insertRow(row);
            m_visibleModules.append(index);
            m_modulesTable->setItem(row, ModuleNameColumn, makeItem(module.dllName(), mono));
            m_modulesTable->setItem(
                row, ModuleEntriesColumn,
                makeItem(QString::number(static_cast<qulonglong>(visibleEntries)), mono));
            m_modulesTable->setItem(row, ModuleIatRvaColumn,
                                    makeItem(hexValue(module.firstThunk(), 8), mono));
        }
    }

    int selectedRow = m_visibleModules.indexOf(previousModule);
    if (selectedRow < 0 && !m_visibleModules.isEmpty()) {
        selectedRow = 0;
    }
    m_currentModule = selectedRow >= 0 ? m_visibleModules.at(selectedRow) : -1;
    if (selectedRow >= 0) {
        m_modulesTable->selectRow(selectedRow);
    }

    m_modulesTable->setUpdatesEnabled(true);
    m_updating = false;
    m_modulesTable->verticalScrollBar()->setValue(
        qMin(scrollValue, m_modulesTable->verticalScrollBar()->maximum()));
    updateFunctions();
}

void ImportsWidget::updateFunctions() {
    const int scrollValue = m_functionsTable->verticalScrollBar()->value();
    const QFont mono = monospaceFont();

    m_functionsTable->setUpdatesEnabled(false);
    m_functionsTable->clearContents();

    if (!m_module || m_currentModule < 0) {
        m_functionsTable->setRowCount(0);
        m_functionsTable->setUpdatesEnabled(true);
        return;
    }
    const std::vector<ImportModule>& modules = m_module->imports();
    if (m_currentModule >= static_cast<int>(modules.size())) {
        m_functionsTable->setRowCount(0);
        m_functionsTable->setUpdatesEnabled(true);
        return;
    }

    const ImportModule& module = modules[static_cast<std::size_t>(m_currentModule)];
    const bool moduleMatches = matches(module.dllName(), m_query);
    std::vector<const ImportEntry*> entries;
    for (const ImportEntry& entry : module.entries()) {
        if (moduleMatches || entryMatches(entry, m_query)) {
            entries.push_back(&entry);
        }
    }

    m_functionsTable->setRowCount(static_cast<int>(entries.size()));
    for (int row = 0; row < static_cast<int>(entries.size()); ++row) {
        const ImportEntry& entry = *entries[static_cast<std::size_t>(row)];
        const bool byOrdinal = entry.kind() == ImportEntry::Kind::Ordinal;
        m_functionsTable->setItem(row, FunctionNameColumn, makeItem(functionText(entry), mono));
        m_functionsTable->setItem(
            row, FunctionHintColumn,
            makeItem(byOrdinal ? QString() : hexValue(entry.hint(), 4), mono));
        m_functionsTable->setItem(
            row, FunctionOrdinalColumn,
            makeItem(byOrdinal ? QString::number(entry.ordinal()) : QString(), mono));
        m_functionsTable->setItem(row, FunctionIatRvaColumn,
                                  makeItem(hexValue(entry.iatRva(), 8), mono));
    }

    m_functionsTable->setUpdatesEnabled(true);
    m_functionsTable->verticalScrollBar()->setValue(
        qMin(scrollValue, m_functionsTable->verticalScrollBar()->maximum()));
}

#include "components/disassembly_table.h"

#include <QApplication>
#include <QCheckBox>
#include <QColor>
#include <QComboBox>
#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QHBoxLayout>
#include <QItemSelectionModel>
#include <QLabel>
#include <QPalette>
#include <QPixmap>
#include <QPushButton>
#include <QStringList>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>

#include <utility>

namespace {
struct DemoLine {
    const char* bytes;
    const char* instruction;
    const char* comment;
};

struct DemoData {
    QVector<DisassemblyLine> lines;
    int entryRow = -1;
    int relocationRow = -1;
    int bookmarkRow = -1;
};

QByteArray parseBytes(const QString& text) {
    QByteArray bytes;
    const QStringList parts = text.split(QLatin1Char(' '), Qt::SkipEmptyParts);
    for (const QString& part : parts) {
        bool ok = false;
        const uint value = part.toUInt(&ok, 16);
        if (ok) {
            bytes.append(static_cast<char>(value));
        }
    }
    return bytes;
}

DemoData buildDemoData() {
    static const DemoLine block[] = {
        {"48 83 EC 28", "sub rsp, 0x28", ""},
        {"48 8B 05 F5 0F 00 00", "mov rax, [rip+0xFF5]", "__security_cookie"},
        {"E8 20 00 00 00", "call 0x140001030", "sub_140001030"},
        {"48 85 C0", "test rax, rax", ""},
        {"74 0A", "jz 0x14000101F", ""},
        {"48 8D 0D E4 0F 00 00", "lea rcx, [rip+0xFE4]", "\"Hello, PEViewer\""},
        {"FF 15 3E 00 00 00", "call qword [rip+0x3E]", "kernel32!GetStdHandle"},
        {"48 89 C1", "mov rcx, rax", ""},
        {"BA 0A 00 00 00", "mov edx, 0xA", ""},
        {"45 33 C0", "xor r8d, r8d", ""},
        {"E8 5B 00 00 00", "call 0x140001080", "kernel32!WriteFile"},
        {"48 83 C4 28", "add rsp, 0x28", ""},
        {"C3", "ret", ""},
        {"0F", "db 0x0F", "invalid instruction"},
        {"48 B8 00 10 00 40 01 00 00 00", "movabs rax, 0x140001000", "relocation target"},
        {"90", "nop", ""},
    };

    DemoData data;
    quint64 address = 0x1000;
    for (int repeat = 0; repeat < 24; ++repeat) {
        for (const DemoLine& source : block) {
            DisassemblyLine line;
            line.address = address;
            line.bytes = parseBytes(QString::fromLatin1(source.bytes));
            line.instruction = QString::fromLatin1(source.instruction);
            line.comment = QString::fromLatin1(source.comment);
            address += static_cast<quint64>(line.bytes.size());
            data.lines.push_back(std::move(line));
        }
    }

    if (!data.lines.isEmpty()) {
        data.entryRow = 0;
        data.lines[0].marker = DisassemblyMarker::EntryPoint;
    }
    for (int row = 0; row < data.lines.size(); ++row) {
        if (data.lines.at(row).instruction.startsWith(QStringLiteral("movabs"))) {
            data.relocationRow = row;
            data.lines[row].marker = DisassemblyMarker::Relocation;
            break;
        }
    }
    for (int row = data.relocationRow + 1; row < data.lines.size(); ++row) {
        if (data.lines.at(row).instruction == QStringLiteral("nop")) {
            data.bookmarkRow = row;
            data.lines[row].marker = DisassemblyMarker::Bookmark;
            data.lines[row].comment = QStringLiteral("bookmark");
            break;
        }
    }
    if (data.lines.size() > 3) {
        data.lines[3].comment = QStringLiteral(
            "A deliberately long comment used to check eliding and tooltips");
    }
    return data;
}

QString markerName(DisassemblyMarker marker) {
    switch (marker) {
        case DisassemblyMarker::EntryPoint:
            return QStringLiteral("entry point");
        case DisassemblyMarker::Relocation:
            return QStringLiteral("relocation");
        case DisassemblyMarker::Bookmark:
            return QStringLiteral("bookmark");
        case DisassemblyMarker::None:
            break;
    }
    return {};
}
}  // namespace

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("DisassemblyTableDemo"));

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("DisassemblyTable visual preview"));
    parser.addHelpOption();
    parser.addOption(
        QCommandLineOption(QStringLiteral("va"), QStringLiteral("Show virtual addresses.")));
    parser.addOption(
        QCommandLineOption(QStringLiteral("dark"), QStringLiteral("Use a dark preview palette.")));
    parser.addOption(QCommandLineOption(QStringLiteral("snapshot"),
                                        QStringLiteral("Save a screenshot and exit."),
                                        QStringLiteral("path")));
    parser.process(app);

    if (parser.isSet(QStringLiteral("dark"))) {
        QPalette palette = app.palette();
        palette.setColor(QPalette::Window, QColor(0x1E, 0x1E, 0x1E));
        palette.setColor(QPalette::WindowText, QColor(0xE4, 0xE4, 0xE4));
        palette.setColor(QPalette::Base, QColor(0x25, 0x25, 0x25));
        palette.setColor(QPalette::AlternateBase, QColor(0x2C, 0x2C, 0x2C));
        palette.setColor(QPalette::Text, QColor(0xE4, 0xE4, 0xE4));
        palette.setColor(QPalette::Button, QColor(0x2C, 0x2C, 0x2C));
        palette.setColor(QPalette::ButtonText, QColor(0xE4, 0xE4, 0xE4));
        palette.setColor(QPalette::Highlight, QColor(0x2D, 0x6C, 0xDF));
        palette.setColor(QPalette::HighlightedText, QColor(0xFF, 0xFF, 0xFF));
        palette.setColor(QPalette::Mid, QColor(0x4A, 0x4A, 0x4A));
        palette.setColor(QPalette::Disabled, QPalette::Text, QColor(0x80, 0x80, 0x80));
        app.setPalette(palette);
        app.setStyleSheet(
            QStringLiteral("QPushButton, QComboBox {"
                           " background-color: #2C2C2C;"
                           " color: #E4E4E4;"
                           " border: 1px solid #4A4A4A;"
                           " padding: 2px 6px;"
                           "}"
                           "QCheckBox, QLabel { color: #E4E4E4; }"));
    }

    const DemoData data = buildDemoData();

    QWidget window;
    window.setWindowTitle(QStringLiteral("DisassemblyTable Demo"));
    window.resize(1280, 720);
    window.setMinimumSize(900, 480);

    auto* toolbar = new QHBoxLayout;
    toolbar->setSpacing(8);
    toolbar->addWidget(new QLabel(QStringLiteral("Address:"), &window));
    auto* addressMode = new QComboBox(&window);
    addressMode->addItem(QStringLiteral("RVA"));
    addressMode->addItem(QStringLiteral("VA"));
    addressMode->setMinimumWidth(72);
    toolbar->addWidget(addressMode);

    auto* showBytes = new QCheckBox(QStringLiteral("Bytes"), &window);
    showBytes->setChecked(true);
    toolbar->addWidget(showBytes);

    toolbar->addSpacing(12);
    auto* highlightRelocation = new QPushButton(QStringLiteral("Highlight relocation"), &window);
    auto* clearHighlight = new QPushButton(QStringLiteral("Clear highlight"), &window);
    auto* goToEntry = new QPushButton(QStringLiteral("Go to entry"), &window);
    toolbar->addWidget(highlightRelocation);
    toolbar->addWidget(clearHighlight);
    toolbar->addWidget(goToEntry);
    toolbar->addStretch(1);

    auto* table = new DisassemblyTable(&window);
    table->setImageBase(0x140000000ULL);
    table->setLines(data.lines);

    auto* status = new QLabel(&window);
    status->setObjectName(QStringLiteral("disassemblyDemoStatus"));
    status->setTextInteractionFlags(Qt::TextSelectableByMouse);
    status->setContentsMargins(4, 0, 4, 0);

    auto updateStatus = [&] {
        const DisassemblyLine* line =
            table->disassemblyModel()->lineAt(table->currentIndex().row());
        if (!line) {
            status->setText(QStringLiteral("No line selected"));
            return;
        }
        const QString modeName = table->addressMode() == DisassemblyTableModel::AddressMode::Rva
                                     ? QStringLiteral("RVA")
                                     : QStringLiteral("VA");
        QString text = QStringLiteral("%1 0x%2  |  %3 bytes  |  %4")
                           .arg(modeName)
                           .arg(table->disassemblyModel()->formattedAddress(*line))
                           .arg(line->bytes.size())
                           .arg(line->instruction);
        if (!line->comment.isEmpty()) {
            text += QStringLiteral("  ;  ") + line->comment;
        }
        if (line->marker != DisassemblyMarker::None) {
            text += QStringLiteral("  [%1]").arg(markerName(line->marker));
        }
        status->setText(text);
    };

    auto* layout = new QVBoxLayout(&window);
    layout->setContentsMargins(12, 12, 12, 12);
    layout->setSpacing(8);
    layout->addLayout(toolbar);
    layout->addWidget(table, 1);
    layout->addWidget(status);

    QObject::connect(addressMode, QOverload<int>::of(&QComboBox::currentIndexChanged), &window,
                     [&](int index) {
                         table->setAddressMode(
                             index == 0 ? DisassemblyTableModel::AddressMode::Rva
                                        : DisassemblyTableModel::AddressMode::Va);
                         updateStatus();
                     });
    QObject::connect(showBytes, &QCheckBox::toggled, &window, [&](bool checked) {
        table->setColumnVisible(DisassemblyTableModel::BytesColumn, checked);
    });
    QObject::connect(highlightRelocation, &QPushButton::clicked, &window, [&] {
        if (data.relocationRow < 0) {
            return;
        }
        table->setHighlightedRow(data.relocationRow);
        table->selectRow(data.relocationRow);
        table->scrollToLine(data.relocationRow);
        updateStatus();
    });
    QObject::connect(clearHighlight, &QPushButton::clicked, &window, [&] {
        table->setHighlightedRow(-1);
        updateStatus();
    });
    QObject::connect(goToEntry, &QPushButton::clicked, &window, [&] {
        if (data.entryRow < 0) {
            return;
        }
        table->selectRow(data.entryRow);
        table->scrollToLine(data.entryRow);
        updateStatus();
    });
    QObject::connect(table->selectionModel(), &QItemSelectionModel::currentRowChanged, &window,
                     [&](const QModelIndex&, const QModelIndex&) { updateStatus(); });

    if (parser.isSet(QStringLiteral("va"))) {
        addressMode->setCurrentIndex(1);
    }
    if (data.relocationRow >= 0) {
        table->setHighlightedRow(data.relocationRow);
        table->selectRow(data.relocationRow);
        table->scrollToLine(data.relocationRow);
    }
    updateStatus();

    window.show();
    if (parser.isSet(QStringLiteral("snapshot"))) {
        const QString path = parser.value(QStringLiteral("snapshot"));
        QTimer::singleShot(50, &window, [&app, &window, path] {
            const QPixmap pixmap = window.grab();
            if (pixmap.isNull()) {
                qWarning("DisassemblyTableDemo: failed to grab the window");
                app.exit(1);
                return;
            }
            if (!pixmap.save(path)) {
                qWarning("DisassemblyTableDemo: failed to save snapshot to %s",
                         qPrintable(path));
                app.exit(1);
                return;
            }
            app.exit(0);
        });
    }
    return app.exec();
}

#include "pe_headers_widget.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QEvent>
#include <QGridLayout>
#include <QLocale>
#include <QStringList>
#include <QTableWidget>
#include <array>
#include <initializer_list>
#include <optional>
#include <type_traits>
#include <utility>

#include "header_table_widget.h"
#include "headers.h"
#include "pe_module.h"

namespace {
QString hexValue(quint64 value, int digits) {
    return QStringLiteral("0x") +
           QString::number(value, 16).toUpper().rightJustified(digits, QLatin1Char('0'));
}

QString timestampText(quint32 value) {
    if (value == 0) {
        return QCoreApplication::translate("PeHeadersWidget", "Not set");
    }
    return QDateTime::fromSecsSinceEpoch(static_cast<qint64>(value), Qt::UTC)
        .toString(QStringLiteral("yyyy-MM-dd HH:mm:ss 'UTC'"));
}

QString byteCount(quint64 value) {
    return QCoreApplication::translate("PeHeadersWidget", "%1 bytes")
        .arg(QLocale(QLocale::English).toString(static_cast<qulonglong>(value)));
}

QString joinFlags(quint32 value, std::initializer_list<std::pair<quint32, const char*>> flags) {
    QStringList names;
    for (const auto& flag : flags) {
        if ((value & flag.first) != 0) {
            names.append(QCoreApplication::translate("PeHeadersWidget", flag.second));
        }
    }
    return names.isEmpty() ? QCoreApplication::translate("PeHeadersWidget", "None")
                           : names.join(QStringLiteral(" · "));
}

template <typename Container>
QString wordList(const Container& values) {
    QStringList words;
    for (const quint16 value : values) {
        words.append(hexValue(value, 4));
    }
    return words.join(QLatin1Char(' '));
}

QString machineDescription(quint16 machine) {
    switch (machine) {
        case IMAGE_FILE_MACHINE_I386:
            return QCoreApplication::translate("PeHeadersWidget", "Intel 386");
        case IMAGE_FILE_MACHINE_R4000:
            return QCoreApplication::translate("PeHeadersWidget", "MIPS");
        case IMAGE_FILE_MACHINE_ARM:
            return QCoreApplication::translate("PeHeadersWidget", "ARM");
        case IMAGE_FILE_MACHINE_THUMB:
            return QCoreApplication::translate("PeHeadersWidget", "ARM Thumb");
        case IMAGE_FILE_MACHINE_ARMNT:
            return QCoreApplication::translate("PeHeadersWidget", "ARM Thumb-2");
        case IMAGE_FILE_MACHINE_IA64:
            return QCoreApplication::translate("PeHeadersWidget", "Intel Itanium");
        case IMAGE_FILE_MACHINE_AMD64:
            return QCoreApplication::translate("PeHeadersWidget", "x64");
        case IMAGE_FILE_MACHINE_ARM64:
            return QCoreApplication::translate("PeHeadersWidget", "ARM64");
        default:
            return QCoreApplication::translate("PeHeadersWidget", "Unknown machine");
    }
}

QString subsystemDescription(quint16 subsystem) {
    switch (subsystem) {
        case IMAGE_SUBSYSTEM_NATIVE:
            return QCoreApplication::translate("PeHeadersWidget", "Native");
        case IMAGE_SUBSYSTEM_WINDOWS_GUI:
            return QCoreApplication::translate("PeHeadersWidget", "Windows GUI");
        case IMAGE_SUBSYSTEM_WINDOWS_CUI:
            return QCoreApplication::translate("PeHeadersWidget", "Windows CUI");
        case IMAGE_SUBSYSTEM_OS2_CUI:
            return QCoreApplication::translate("PeHeadersWidget", "OS/2 CUI");
        case IMAGE_SUBSYSTEM_POSIX_CUI:
            return QCoreApplication::translate("PeHeadersWidget", "POSIX CUI");
        case IMAGE_SUBSYSTEM_WINDOWS_CE_GUI:
            return QCoreApplication::translate("PeHeadersWidget", "Windows CE GUI");
        case IMAGE_SUBSYSTEM_EFI_APPLICATION:
            return QCoreApplication::translate("PeHeadersWidget", "EFI application");
        case IMAGE_SUBSYSTEM_EFI_BOOT_SERVICE_DRIVER:
            return QCoreApplication::translate("PeHeadersWidget", "EFI boot service driver");
        case IMAGE_SUBSYSTEM_EFI_RUNTIME_DRIVER:
            return QCoreApplication::translate("PeHeadersWidget", "EFI runtime driver");
        case IMAGE_SUBSYSTEM_EFI_ROM:
            return QCoreApplication::translate("PeHeadersWidget", "EFI ROM");
        case IMAGE_SUBSYSTEM_XBOX:
            return QCoreApplication::translate("PeHeadersWidget", "Xbox");
        case IMAGE_SUBSYSTEM_WINDOWS_BOOT_APPLICATION:
            return QCoreApplication::translate("PeHeadersWidget", "Windows boot application");
        default:
            return QCoreApplication::translate("PeHeadersWidget", "Unknown subsystem");
    }
}

QString magicDescription(quint16 magic) {
    switch (magic) {
        case IMAGE_NT_OPTIONAL_HDR32_MAGIC:
            return QCoreApplication::translate("PeHeadersWidget", "PE32");
        case IMAGE_NT_OPTIONAL_HDR64_MAGIC:
            return QCoreApplication::translate("PeHeadersWidget", "PE32+");
        default:
            return QCoreApplication::translate("PeHeadersWidget", "Unknown optional header");
    }
}

void addRow(QVector<HeaderField>& rows, const char* name, const QString& value,
            const QString& description) {
    rows.append({QString::fromLatin1(name), value, description});
}

QVector<HeaderField> dosRows(const DosHeader& header) {
    QVector<HeaderField> rows;
    addRow(rows, "e_magic", hexValue(header.magic(), 4),
           QCoreApplication::translate("PeHeadersWidget", "MZ signature"));
    addRow(rows, "e_cblp", hexValue(header.bytesOnLastPage(), 4),
           QCoreApplication::translate("PeHeadersWidget", "Bytes on last page of file"));
    addRow(rows, "e_cp", hexValue(header.pagesInFile(), 4),
           QCoreApplication::translate("PeHeadersWidget", "Pages in file"));
    addRow(rows, "e_crlc", hexValue(header.relocations(), 4),
           QCoreApplication::translate("PeHeadersWidget", "Relocations"));
    addRow(rows, "e_cparhdr", hexValue(header.headerParagraphs(), 4),
           QCoreApplication::translate("PeHeadersWidget", "Size of header in paragraphs"));
    addRow(rows, "e_minalloc", hexValue(header.minimumExtraParagraphs(), 4),
           QCoreApplication::translate("PeHeadersWidget", "Minimum extra paragraphs needed"));
    addRow(rows, "e_maxalloc", hexValue(header.maximumExtraParagraphs(), 4),
           QCoreApplication::translate("PeHeadersWidget", "Maximum extra paragraphs needed"));
    addRow(rows, "e_ss", hexValue(header.initialSs(), 4),
           QCoreApplication::translate("PeHeadersWidget", "Initial relative SS value"));
    addRow(rows, "e_sp", hexValue(header.initialSp(), 4),
           QCoreApplication::translate("PeHeadersWidget", "Initial SP value"));
    addRow(rows, "e_csum", hexValue(header.checksum(), 4),
           QCoreApplication::translate("PeHeadersWidget", "Checksum"));
    addRow(rows, "e_ip", hexValue(header.initialIp(), 4),
           QCoreApplication::translate("PeHeadersWidget", "Initial IP value"));
    addRow(rows, "e_cs", hexValue(header.initialCs(), 4),
           QCoreApplication::translate("PeHeadersWidget", "Initial relative CS value"));
    addRow(rows, "e_lfarlc", hexValue(header.relocationTableOffset(), 4),
           QCoreApplication::translate("PeHeadersWidget", "Address of relocation table"));
    addRow(rows, "e_ovno", hexValue(header.overlayNumber(), 4),
           QCoreApplication::translate("PeHeadersWidget", "Overlay number"));
    addRow(rows, "e_res[4]", wordList(header.reserved()),
           QCoreApplication::translate("PeHeadersWidget", "Reserved"));
    addRow(rows, "e_oemid", hexValue(header.oemId(), 4),
           QCoreApplication::translate("PeHeadersWidget", "OEM identifier"));
    addRow(rows, "e_oeminfo", hexValue(header.oemInfo(), 4),
           QCoreApplication::translate("PeHeadersWidget", "OEM information"));
    addRow(rows, "e_res2[10]", wordList(header.reserved2()),
           QCoreApplication::translate("PeHeadersWidget", "Reserved"));
    addRow(rows, "e_lfanew", hexValue(header.ntHeadersOffset(), 8),
           QCoreApplication::translate("PeHeadersWidget", "File offset of the NT headers"));
    return rows;
}

QVector<HeaderField> fileRows(const FileHeader& header) {
    QVector<HeaderField> rows;
    addRow(rows, "Machine", hexValue(header.machine(), 4), machineDescription(header.machine()));
    addRow(rows, "NumberOfSections", hexValue(header.numberOfSections(), 4),
           QCoreApplication::translate("PeHeadersWidget", "%1 sections")
               .arg(static_cast<uint>(header.numberOfSections())));
    addRow(rows, "TimeDateStamp", hexValue(header.timeDateStamp(), 8),
           timestampText(header.timeDateStamp()));
    addRow(rows, "PointerToSymbolTable", hexValue(header.pointerToSymbolTable(), 8),
           QCoreApplication::translate("PeHeadersWidget", "File offset of the COFF symbol table"));
    addRow(rows, "NumberOfSymbols", hexValue(header.numberOfSymbols(), 8),
           QCoreApplication::translate("PeHeadersWidget", "Number of COFF symbols"));
    addRow(rows, "SizeOfOptionalHeader", hexValue(header.sizeOfOptionalHeader(), 4),
           byteCount(header.sizeOfOptionalHeader()));
    addRow(
        rows, "Characteristics", hexValue(header.characteristics(), 4),
        joinFlags(
            header.characteristics(),
            {{IMAGE_FILE_RELOCS_STRIPPED,
              QT_TRANSLATE_NOOP("PeHeadersWidget", "Relocations stripped")},
             {IMAGE_FILE_EXECUTABLE_IMAGE, QT_TRANSLATE_NOOP("PeHeadersWidget", "Executable")},
             {IMAGE_FILE_LINE_NUMS_STRIPPED,
              QT_TRANSLATE_NOOP("PeHeadersWidget", "Line numbers stripped")},
             {IMAGE_FILE_LOCAL_SYMS_STRIPPED,
              QT_TRANSLATE_NOOP("PeHeadersWidget", "Local symbols stripped")},
             {IMAGE_FILE_AGGRESIVE_WS_TRIM,
              QT_TRANSLATE_NOOP("PeHeadersWidget", "Aggressively trim working set")},
             {IMAGE_FILE_LARGE_ADDRESS_AWARE,
              QT_TRANSLATE_NOOP("PeHeadersWidget", "Large address aware")},
             {IMAGE_FILE_BYTES_REVERSED_LO,
              QT_TRANSLATE_NOOP("PeHeadersWidget", "Bytes reversed low")},
             {IMAGE_FILE_32BIT_MACHINE, QT_TRANSLATE_NOOP("PeHeadersWidget", "32-bit machine")},
             {IMAGE_FILE_DEBUG_STRIPPED,
              QT_TRANSLATE_NOOP("PeHeadersWidget", "Debug information stripped")},
             {IMAGE_FILE_REMOVABLE_RUN_FROM_SWAP,
              QT_TRANSLATE_NOOP("PeHeadersWidget", "Removable run from swap")},
             {IMAGE_FILE_NET_RUN_FROM_SWAP,
              QT_TRANSLATE_NOOP("PeHeadersWidget", "Net run from swap")},
             {IMAGE_FILE_SYSTEM, QT_TRANSLATE_NOOP("PeHeadersWidget", "System file")},
             {IMAGE_FILE_DLL, QT_TRANSLATE_NOOP("PeHeadersWidget", "DLL")},
             {IMAGE_FILE_UP_SYSTEM_ONLY, QT_TRANSLATE_NOOP("PeHeadersWidget", "Uniprocessor only")},
             {IMAGE_FILE_BYTES_REVERSED_HI,
              QT_TRANSLATE_NOOP("PeHeadersWidget", "Bytes reversed high")}}));
    return rows;
}

template <typename T>
QVector<HeaderField> optionalRows(const OptionalHeader& header) {
    constexpr bool is64 = std::is_same<T, IMAGE_OPTIONAL_HEADER64>::value;
    const int pointerDigits = is64 ? 16 : 8;
    QVector<HeaderField> rows;
    addRow(rows, "Magic", hexValue(header.magic(), 4), magicDescription(header.magic()));
    addRow(rows, "MajorLinkerVersion", hexValue(header.linkerVersion().first, 2),
           QCoreApplication::translate("PeHeadersWidget", "Linker major version"));
    addRow(rows, "MinorLinkerVersion", hexValue(header.linkerVersion().second, 2),
           QCoreApplication::translate("PeHeadersWidget", "Linker minor version"));
    addRow(rows, "SizeOfCode", hexValue(header.sizeOfCode(), 8), byteCount(header.sizeOfCode()));
    addRow(rows, "SizeOfInitializedData", hexValue(header.sizeOfInitializedData(), 8),
           byteCount(header.sizeOfInitializedData()));
    addRow(rows, "SizeOfUninitializedData", hexValue(header.sizeOfUninitializedData(), 8),
           byteCount(header.sizeOfUninitializedData()));
    addRow(rows, "AddressOfEntryPoint", hexValue(header.entryPointRva(), 8),
           QCoreApplication::translate("PeHeadersWidget", "RVA of the entry point"));
    addRow(rows, "BaseOfCode", hexValue(header.baseOfCode(), 8),
           QCoreApplication::translate("PeHeadersWidget", "RVA of the beginning of code"));
    if constexpr (std::is_same<T, IMAGE_OPTIONAL_HEADER32>::value) {
        const std::optional<quint32> baseOfData = header.baseOfData();
        addRow(rows, "BaseOfData", hexValue(*baseOfData, 8),
               QCoreApplication::translate("PeHeadersWidget", "RVA of the beginning of data"));
    }
    addRow(rows, "ImageBase", hexValue(header.imageBase(), pointerDigits),
           QCoreApplication::translate("PeHeadersWidget", "Preferred load address"));
    addRow(rows, "SectionAlignment", hexValue(header.sectionAlignment(), 8),
           QCoreApplication::translate("PeHeadersWidget", "Alignment of sections in memory"));
    addRow(rows, "FileAlignment", hexValue(header.fileAlignment(), 8),
           QCoreApplication::translate("PeHeadersWidget", "Alignment of sections in the file"));
    addRow(rows, "MajorOperatingSystemVersion", hexValue(header.operatingSystemVersion().first, 4),
           QCoreApplication::translate("PeHeadersWidget", "Required OS major version"));
    addRow(rows, "MinorOperatingSystemVersion", hexValue(header.operatingSystemVersion().second, 4),
           QCoreApplication::translate("PeHeadersWidget", "Required OS minor version"));
    addRow(rows, "MajorImageVersion", hexValue(header.imageVersion().first, 4),
           QCoreApplication::translate("PeHeadersWidget", "Image major version"));
    addRow(rows, "MinorImageVersion", hexValue(header.imageVersion().second, 4),
           QCoreApplication::translate("PeHeadersWidget", "Image minor version"));
    addRow(rows, "MajorSubsystemVersion", hexValue(header.subsystemVersion().first, 4),
           QCoreApplication::translate("PeHeadersWidget", "Required subsystem major version"));
    addRow(rows, "MinorSubsystemVersion", hexValue(header.subsystemVersion().second, 4),
           QCoreApplication::translate("PeHeadersWidget", "Required subsystem minor version"));
    addRow(rows, "Win32VersionValue", hexValue(header.win32VersionValue(), 8),
           QCoreApplication::translate("PeHeadersWidget", "Reserved"));
    addRow(rows, "SizeOfImage", hexValue(header.sizeOfImage(), 8), byteCount(header.sizeOfImage()));
    addRow(rows, "SizeOfHeaders", hexValue(header.sizeOfHeaders(), 8),
           byteCount(header.sizeOfHeaders()));
    addRow(rows, "CheckSum", hexValue(header.checksum(), 8),
           QCoreApplication::translate("PeHeadersWidget", "Image checksum"));
    addRow(rows, "Subsystem", hexValue(header.subsystem(), 4),
           subsystemDescription(header.subsystem()));
    addRow(rows, "DllCharacteristics", hexValue(header.dllCharacteristics(), 4),
           joinFlags(
               header.dllCharacteristics(),
               {{IMAGE_DLLCHARACTERISTICS_HIGH_ENTROPY_VA,
                 QT_TRANSLATE_NOOP("PeHeadersWidget", "High entropy VA")},
                {IMAGE_DLLCHARACTERISTICS_DYNAMIC_BASE,
                 QT_TRANSLATE_NOOP("PeHeadersWidget", "Dynamic base")},
                {IMAGE_DLLCHARACTERISTICS_FORCE_INTEGRITY,
                 QT_TRANSLATE_NOOP("PeHeadersWidget", "Force integrity")},
                {IMAGE_DLLCHARACTERISTICS_NX_COMPAT,
                 QT_TRANSLATE_NOOP("PeHeadersWidget", "NX compatible")},
                {IMAGE_DLLCHARACTERISTICS_NO_ISOLATION,
                 QT_TRANSLATE_NOOP("PeHeadersWidget", "No isolation")},
                {IMAGE_DLLCHARACTERISTICS_NO_SEH, QT_TRANSLATE_NOOP("PeHeadersWidget", "No SEH")},
                {IMAGE_DLLCHARACTERISTICS_NO_BIND, QT_TRANSLATE_NOOP("PeHeadersWidget", "No bind")},
                {IMAGE_DLLCHARACTERISTICS_APPCONTAINER,
                 QT_TRANSLATE_NOOP("PeHeadersWidget", "AppContainer")},
                {IMAGE_DLLCHARACTERISTICS_WDM_DRIVER,
                 QT_TRANSLATE_NOOP("PeHeadersWidget", "WDM driver")},
                {IMAGE_DLLCHARACTERISTICS_GUARD_CF,
                 QT_TRANSLATE_NOOP("PeHeadersWidget", "Control Flow Guard")},
                {IMAGE_DLLCHARACTERISTICS_TERMINAL_SERVER_AWARE,
                 QT_TRANSLATE_NOOP("PeHeadersWidget", "Terminal Server aware")}}));
    addRow(rows, "SizeOfStackReserve", hexValue(header.sizeOfStackReserve(), pointerDigits),
           QCoreApplication::translate("PeHeadersWidget", "Stack reserve size"));
    addRow(rows, "SizeOfStackCommit", hexValue(header.sizeOfStackCommit(), pointerDigits),
           QCoreApplication::translate("PeHeadersWidget", "Stack commit size"));
    addRow(rows, "SizeOfHeapReserve", hexValue(header.sizeOfHeapReserve(), pointerDigits),
           QCoreApplication::translate("PeHeadersWidget", "Heap reserve size"));
    addRow(rows, "SizeOfHeapCommit", hexValue(header.sizeOfHeapCommit(), pointerDigits),
           QCoreApplication::translate("PeHeadersWidget", "Heap commit size"));
    addRow(rows, "LoaderFlags", hexValue(header.loaderFlags(), 8),
           QCoreApplication::translate("PeHeadersWidget", "Reserved"));
    addRow(rows, "NumberOfRvaAndSizes", hexValue(header.numberOfRvaAndSizes(), 8),
           QCoreApplication::translate("PeHeadersWidget", "Number of data directories"));
    return rows;
}
}  // namespace

PeHeadersWidget::PeHeadersWidget(QWidget* parent) : QWidget(parent) {
    setObjectName(QStringLiteral("peHeadersWidget"));

    m_dosTable = new HeaderTableWidget(this);
    m_dosTable->setObjectName(QStringLiteral("dosHeaderSection"));
    m_dosTable->table()->setObjectName(QStringLiteral("dosHeaderTable"));

    m_fileTable = new HeaderTableWidget(this);
    m_fileTable->setObjectName(QStringLiteral("fileHeaderSection"));
    m_fileTable->table()->setObjectName(QStringLiteral("fileHeaderTable"));

    m_optionalTable = new HeaderTableWidget(this);
    m_optionalTable->setObjectName(QStringLiteral("optionalHeaderSection"));
    m_optionalTable->table()->setObjectName(QStringLiteral("optionalHeaderTable"));

    // DOS header on the left; file and optional headers stacked on the right.
    auto* layout = new QGridLayout(this);
    layout->setContentsMargins(12, 12, 12, 12);
    layout->setHorizontalSpacing(12);
    layout->setVerticalSpacing(12);
    layout->addWidget(m_dosTable, 0, 0, 2, 1);
    layout->addWidget(m_fileTable, 0, 1);
    layout->addWidget(m_optionalTable, 1, 1);
    layout->setColumnStretch(0, 1);
    layout->setColumnStretch(1, 1);
    layout->setRowStretch(0, 1);
    layout->setRowStretch(1, 1);

    retranslateUi();
}

void PeHeadersWidget::setPeModule(const PeModule* file) {
    setDosHeader(file ? &file->dosHeader() : nullptr);
    setFileHeader(file ? &file->ntHeaders().fileHeader() : nullptr);
    setOptionalHeader(file ? &file->ntHeaders().optionalHeader() : nullptr);
}

void PeHeadersWidget::setDosHeader(const DosHeader* header) {
    m_dosHeader = header;
    updateDosTable();
}

void PeHeadersWidget::setFileHeader(const FileHeader* header) {
    m_fileHeader = header;
    updateFileTable();
}

void PeHeadersWidget::setOptionalHeader(const OptionalHeader* header) {
    m_optionalHeader = header;
    updateOptionalTable();
}

void PeHeadersWidget::clear() {
    m_dosHeader = nullptr;
    m_fileHeader = nullptr;
    m_optionalHeader = nullptr;
    m_dosTable->clearRows();
    m_fileTable->clearRows();
    m_optionalTable->clearRows();
}

void PeHeadersWidget::retranslateUi() {
    m_dosTable->setTitle(QCoreApplication::translate("PeHeadersWidget", "DOS Header"));
    m_fileTable->setTitle(QCoreApplication::translate("PeHeadersWidget", "File Header"));
    m_optionalTable->setTitle(QCoreApplication::translate("PeHeadersWidget", "Optional Header"));
    m_dosTable->retranslateUi();
    m_fileTable->retranslateUi();
    m_optionalTable->retranslateUi();
    updateDosTable();
    updateFileTable();
    updateOptionalTable();
}

void PeHeadersWidget::changeEvent(QEvent* event) {
    QWidget::changeEvent(event);
    if (event->type() == QEvent::LanguageChange) {
        retranslateUi();
    }
}

void PeHeadersWidget::updateDosTable() {
    if (m_dosHeader) {
        m_dosTable->setRows(dosRows(*m_dosHeader));
    } else {
        m_dosTable->clearRows();
    }
}

void PeHeadersWidget::updateFileTable() {
    if (m_fileHeader) {
        m_fileTable->setRows(fileRows(*m_fileHeader));
    } else {
        m_fileTable->clearRows();
    }
}

void PeHeadersWidget::updateOptionalTable() {
    if (!m_optionalHeader) {
        m_optionalTable->clearRows();
        return;
    }
    if (m_optionalHeader->isPe32Plus()) {
        m_optionalTable->setRows(optionalRows<IMAGE_OPTIONAL_HEADER64>(*m_optionalHeader));
    } else {
        m_optionalTable->setRows(optionalRows<IMAGE_OPTIONAL_HEADER32>(*m_optionalHeader));
    }
}

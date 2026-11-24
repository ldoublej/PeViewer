#include <pe_file_data_source.h>
#include <pe_module.h>
#include <pe_structs.h>
#include <relocations.h>

#include <QApplication>
#include <QDir>
#include <QPalette>
#include <QTableWidget>
#include <QTemporaryDir>
#include <cstddef>
#include <iostream>
#include <stdexcept>

#include "components/relocations_widget.h"
#include "dependencies_test_support.h"

namespace {
using DependencyTests::require;

QByteArray makePeWithRelocations(bool is64) {
    QByteArray bytes = DependencyTests::makePe({}, is64);
    const std::size_t optionalOffset = 0x98;
    const std::size_t dataDirectoryOffset = is64 ? offsetof(IMAGE_OPTIONAL_HEADER64, DataDirectory)
                                                 : offsetof(IMAGE_OPTIONAL_HEADER32, DataDirectory);
    const int directoryOffset =
        static_cast<int>(optionalOffset + dataDirectoryOffset +
                         IMAGE_DIRECTORY_ENTRY_BASERELOC * sizeof(IMAGE_DATA_DIRECTORY));

    IMAGE_DATA_DIRECTORY directory{};
    directory.VirtualAddress = 0x1000;
    directory.Size = 16;
    DependencyTests::put(bytes, directoryOffset, directory);

    IMAGE_BASE_RELOCATION block{};
    block.VirtualAddress = 0x1000;
    block.SizeOfBlock = 16;
    DependencyTests::put(bytes, 0x200, block);
    DependencyTests::put(bytes, 0x208, quint16(0x3010));
    DependencyTests::put(bytes, 0x20a, quint16(0xA020));
    DependencyTests::put(bytes, 0x20c, quint16(0));
    DependencyTests::put(bytes, 0x20e, quint16(0));
    return bytes;
}

void testRelocations(bool is64) {
    QTemporaryDir temporary;
    require(temporary.isValid(), "Temporary directory failed");
    const QString path =
        QDir(temporary.path())
            .filePath(is64 ? QStringLiteral("x64.exe") : QStringLiteral("x86.exe"));
    DependencyTests::writeFile(path, makePeWithRelocations(is64));

    PeFileDataSource source(path);
    PeModule module(source);
    module.parse();

    const Relocations& relocations = module.relocations();
    require(relocations.isPresent(), "The relocation directory was not detected");
    require(relocations.blocks().size() == 1, "Unexpected relocation block count");
    const RelocationBlock& block = relocations.blocks().front();
    require(block.virtualAddress() == 0x1000 && block.sizeOfBlock() == 16,
            "Relocation block header is incorrect");
    require(block.entries().size() == 4, "Relocation entries were not parsed");
    require(block.entries()[0].type() == IMAGE_REL_BASED_HIGHLOW &&
                block.entries()[0].offset() == 0x10 && block.entries()[0].rva() == 0x1010,
            "HIGHLOW relocation entry is incorrect");
    require(block.entries()[1].type() == IMAGE_REL_BASED_DIR64 &&
                block.entries()[1].offset() == 0x20 && block.entries()[1].rva() == 0x1020,
            "DIR64 relocation entry is incorrect");
    require(block.entries()[2].isAbsolute() && block.entries()[3].isAbsolute(),
            "Absolute padding entries were not preserved");

    RelocationsWidget widget;
    auto* blocks = widget.findChild<QTableWidget*>(QStringLiteral("relocationBlocksTable"));
    auto* entries = widget.findChild<QTableWidget*>(QStringLiteral("relocationEntriesTable"));
    require(blocks && entries, "Relocation tables are missing");
    widget.setPeModule(&module);
    require(blocks->rowCount() == 1 && entries->rowCount() == 4,
            "Relocation widget did not show the parsed entries");
    require(blocks->item(0, 0)->text() == QStringLiteral("0x00001000") &&
                blocks->item(0, 2)->text() == QStringLiteral("4"),
            "Relocation block row is incorrect");
    require(entries->item(0, 0)->text() == QStringLiteral("IMAGE_REL_BASED_HIGHLOW(3)") &&
                entries->item(0, 2)->text() == QStringLiteral("0x00001010"),
            "Relocation entry row is incorrect");

    blocks->selectRow(0);
    entries->setFocus();
    QApplication::processEvents();
    require(blocks->currentRow() == 0 && !blocks->selectedItems().isEmpty(),
            "The selected block was cleared when the entries table got focus");
    require(blocks->palette().color(QPalette::Inactive, QPalette::Highlight) ==
                blocks->palette().color(QPalette::Active, QPalette::Highlight),
            "The selected block uses a different inactive highlight color");

    widget.clear();
    require(blocks->rowCount() == 0 && entries->rowCount() == 0,
            "Clearing the relocation widget kept its rows");
}

void testMissingDirectory(PeModule& module) {
    require(!module.relocations().isPresent() && module.relocations().blocks().empty(),
            "A module without relocations still reported a table");
}

void testMalformedBlock(const QByteArray& bytes) {
    QTemporaryDir temporary;
    require(temporary.isValid(), "Temporary directory failed");
    const QString path = QDir(temporary.path()).filePath(QStringLiteral("bad.exe"));
    DependencyTests::writeFile(path, bytes);

    PeFileDataSource source(path);
    PeModule module(source);
    DependencyTests::expectException<ParseError>([&] { module.parse(); });
}

void tests(PeModule& moduleWithoutRelocations) {
    testMissingDirectory(moduleWithoutRelocations);
    testRelocations(false);
    testRelocations(true);

    QByteArray bad = makePeWithRelocations(false);
    DependencyTests::put(bad, 0x204, quint32(32));
    testMalformedBlock(bad);
}
}  // namespace

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);

    QTemporaryDir temporary;
    if (!temporary.isValid()) {
        return 1;
    }
    const QDir dir(temporary.path());
    const QString path = dir.filePath(QStringLiteral("plain.exe"));
    DependencyTests::writePe(dir, QStringLiteral("plain.exe"));

    try {
        PeFileDataSource source(path);
        PeModule module(source);
        module.parse();
        tests(module);
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}

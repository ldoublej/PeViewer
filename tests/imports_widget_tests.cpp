#include <pe_file_data_source.h>
#include <pe_module.h>
#include <pe_structs.h>

#include <QApplication>
#include <QDir>
#include <QLineEdit>
#include <QTableWidget>
#include <QTemporaryDir>
#include <cstddef>
#include <cstring>
#include <iostream>
#include <stdexcept>

#include "components/imports_widget.h"
#include "dependencies_test_support.h"

namespace {
using DependencyTests::require;

QByteArray makePeWithImports() {
    QByteArray bytes = DependencyTests::makePe({}, false);
    const std::size_t optionalOffset = 0x98;
    const std::size_t dataDirectoryOffset =
        optionalOffset + offsetof(IMAGE_OPTIONAL_HEADER32, DataDirectory);
    const int importDirectoryOffset = static_cast<int>(
        dataDirectoryOffset + IMAGE_DIRECTORY_ENTRY_IMPORT * sizeof(IMAGE_DATA_DIRECTORY));

    IMAGE_DATA_DIRECTORY directory{};
    directory.VirtualAddress = 0x1000;
    directory.Size = 40;
    DependencyTests::put(bytes, importDirectoryOffset, directory);

    IMAGE_IMPORT_DESCRIPTOR descriptor{};
    descriptor.OriginalFirstThunk = 0x1080;
    descriptor.Name = 0x1060;
    descriptor.FirstThunk = 0x10a0;
    DependencyTests::put(bytes, 0x200, descriptor);

    DependencyTests::put(bytes, 0x280, quint32(0x10c0));
    DependencyTests::put(bytes, 0x284, quint32(0x80000007));
    DependencyTests::put(bytes, 0x288, quint32(0));
    DependencyTests::put(bytes, 0x2a0, quint32(0x10c0));
    DependencyTests::put(bytes, 0x2a4, quint32(0x80000007));
    DependencyTests::put(bytes, 0x2a8, quint32(0));

    std::memcpy(bytes.data() + 0x260, "test.dll", 8);
    DependencyTests::put(bytes, 0x2c0, quint16(1));
    std::memcpy(bytes.data() + 0x2c2, "FuncA", 5);
    return bytes;
}

void testSearch(PeModule& module) {
    ImportsWidget widget;
    auto* modules = widget.findChild<QTableWidget*>(QStringLiteral("importModulesTable"));
    auto* functions = widget.findChild<QTableWidget*>(QStringLiteral("importFunctionsTable"));
    auto* search = widget.findChild<QLineEdit*>(QStringLiteral("importsSearch"));
    require(modules && functions && search, "Import tables or search box are missing");

    widget.setPeModule(&module);
    require(modules->rowCount() == 1 && functions->rowCount() == 2, "Import data was not loaded");
    require(modules->item(0, 1)->text() == QStringLiteral("2"),
            "The unfiltered entry count is incorrect");

    search->setText(QStringLiteral("FuncA"));
    QApplication::processEvents();
    require(modules->rowCount() == 1 && modules->item(0, 1)->text() == QStringLiteral("1") &&
                functions->rowCount() == 1 &&
                functions->item(0, 0)->text() == QStringLiteral("FuncA"),
            "Filtering by function name did not update both tables");

    search->setText(QStringLiteral("7"));
    QApplication::processEvents();
    require(modules->item(0, 1)->text() == QStringLiteral("1") && functions->rowCount() == 1 &&
                functions->item(0, 0)->text() == QStringLiteral("#7"),
            "Filtering by ordinal did not update both tables");

    search->setText(QStringLiteral("test"));
    QApplication::processEvents();
    require(modules->item(0, 1)->text() == QStringLiteral("2") && functions->rowCount() == 2,
            "Filtering by module name hid its functions");

    search->clear();
    QApplication::processEvents();
    require(modules->item(0, 1)->text() == QStringLiteral("2") && functions->rowCount() == 2,
            "Clearing the search did not restore the import table");
}
}  // namespace

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);

    QTemporaryDir temporary;
    if (!temporary.isValid()) {
        return 1;
    }
    const QDir dir(temporary.path());
    const QString path = dir.filePath(QStringLiteral("imports.exe"));
    DependencyTests::writeFile(path, makePeWithImports());
    try {
        PeFileDataSource source(path);
        PeModule module(source);
        module.parse();
        testSearch(module);
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}

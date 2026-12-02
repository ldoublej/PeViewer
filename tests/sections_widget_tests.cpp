#include <pe_file_data_source.h>
#include <pe_module.h>

#include <QApplication>
#include <QDir>
#include <QLabel>
#include <QTableWidget>
#include <QTemporaryDir>
#include <iostream>
#include <stdexcept>

#include "components/sections_widget.h"
#include "dependencies_test_support.h"

namespace {
using DependencyTests::require;

QTableWidget* table(const SectionsWidget& widget) {
    QTableWidget* result = widget.findChild<QTableWidget*>(QStringLiteral("sectionsTable"));
    require(result != nullptr, "Sections table is missing");
    return result;
}

void testSections(PeModule& module) {
    SectionsWidget widget;
    QTableWidget* sections = table(widget);
    require(sections->rowCount() == 0, "A fresh sections widget is not empty");

    widget.setPeModule(&module);
    require(sections->rowCount() == 1, "The section row was not added");
    require(sections->item(0, 0)->text() == QStringLiteral(".idata"), "Section name is incorrect");
    require(sections->item(0, 1)->text() == QStringLiteral("0x00001000"),
            "Section virtual address is incorrect");
    require(sections->item(0, 3)->text() == QStringLiteral("0x00000200"),
            "Section raw offset is incorrect");
    require(sections->item(0, 4)->text() == QStringLiteral("0x00000200"),
            "Section raw size is incorrect");

    auto* title = widget.findChild<QLabel*>(QStringLiteral("sectionsTitle"));
    require(title && title->text() == QStringLiteral("Sections"), "Sections title is incorrect");
    require(sections->horizontalHeaderItem(0)->text() == QStringLiteral("Name") &&
                sections->horizontalHeaderItem(6)->text() == QStringLiteral("Flags"),
            "Sections table columns are incorrect");

    widget.clear();
    require(sections->rowCount() == 0, "Clearing the sections widget kept its rows");
}

void testLiveModuleChange(PeModule& first, PeModule& second) {
    SectionsWidget widget;
    QTableWidget* sections = table(widget);
    widget.setPeModule(&first);
    widget.setPeModule(&second);
    require(sections->rowCount() == 1 && sections->item(0, 0)->text() == QStringLiteral(".idata"),
            "Replacing the module did not rebuild the table");
}
}  // namespace

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);

    QTemporaryDir temporary;
    if (!temporary.isValid()) {
        return 1;
    }
    const QDir dir(temporary.path());
    DependencyTests::writePe(dir, QStringLiteral("sections.exe"));

    try {
        PeFileDataSource source(dir.filePath(QStringLiteral("sections.exe")));
        PeModule module(source);
        module.parse();
        PeFileDataSource otherSource(dir.filePath(QStringLiteral("sections.exe")));
        PeModule other(otherSource);
        other.parse();

        testSections(module);
        testLiveModuleChange(module, other);
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}

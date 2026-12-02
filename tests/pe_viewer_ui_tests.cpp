#include <SARibbonApplicationButton.h>
#include <SARibbonBar.h>
#include <SARibbonCategory.h>
#include <SARibbonMenu.h>
#include <SARibbonPanel.h>
#include <SARibbonQuickAccessBar.h>
#include <editor.h>

#include <QAbstractItemView>
#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QCompleter>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QFontMetrics>
#include <QIcon>
#include <QImage>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QMenuBar>
#include <QPixmap>
#include <QPushButton>
#include <QSettings>
#include <QStackedWidget>
#include <QStatusBar>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QToolButton>
#include <QTreeView>
#include <QWidget>
#include <iostream>
#include <stdexcept>

#include "components/active_module_controller.h"
#include "components/active_module_selector.h"
#include "components/dependency_tree_model.h"
#include "dependencies_test_support.h"
#include "dependency_graph.h"
#include "dialogs/about_dialog.h"
#include "document.h"
#include "document_manager.h"
#include "editor_registration.h"
#include "editors/headers_editor_view.h"
#include "editors/pe_editor.h"
#include "language_manager.h"
#include "pe_viewer.h"

namespace {
void require(bool condition, const char* message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

void testActiveModuleSelector() {
    QTemporaryDir temporary;
    require(temporary.isValid(), "Temporary directory failed");
    const QDir dir(temporary.path());
    DependencyTests::writePe(dir, QStringLiteral("selector.exe"), {QStringLiteral("a.dll")});
    DependencyTests::writePe(dir, QStringLiteral("a.dll"));
    const QString path = dir.filePath(QStringLiteral("selector.exe"));

    Document document(path, FileLocatorOptions{});
    const ModuleNode& root = document.graph().root();
    const ModuleNode* dependency = nullptr;
    for (const DependencyEdge& edge : root.dependencies()) {
        if (edge.module) {
            dependency = edge.module;
            break;
        }
    }
    require(dependency != nullptr, "The selector fixture dependency was not resolved");

    ActiveModuleSelector selector;
    QObject context;
    const ModuleNode* emittedModule = nullptr;
    QObject::connect(&selector, &ActiveModuleSelector::moduleSelected, &context,
                     [&](const ModuleNode* module) { emittedModule = module; });
    selector.setContext(document.graph(), dependency);
    selector.show();
    QApplication::processEvents();
    require(!selector.isModal(), "The active module selector is modal");
    auto* buttons = selector.findChild<QDialogButtonBox*>();
    require(buttons && buttons->button(QDialogButtonBox::Close) &&
                !buttons->button(QDialogButtonBox::Ok),
            "The active module selector still has a selection button");
    auto* tree = selector.findChild<QTreeView*>(QStringLiteral("dependencyTreeView"));
    auto* model = tree ? qobject_cast<DependencyTreeModel*>(tree->model()) : nullptr;
    require(tree && model, "The active module selector has no dependency tree");
    require(
        model->moduleFromIndex(tree->currentIndex()) == dependency && emittedModule == dependency,
        "The current module was not selected by default");

    const QModelIndex rootIndex = tree->model()->index(0, 0);
    require(rootIndex.isValid(), "The dependency tree has no root row");
    if (tree->model()->canFetchMore(rootIndex)) {
        tree->model()->fetchMore(rootIndex);
    }
    tree->expand(rootIndex);
    QApplication::processEvents();

    const QModelIndex dependencyIndex = tree->model()->index(0, 0, rootIndex);
    require(dependencyIndex.isValid(), "The dependency tree has no module row");
    const QPixmap rootPixmap = rootIndex.data(Qt::DecorationRole).value<QIcon>().pixmap(16, 16);
    const QPixmap dependencyPixmap =
        dependencyIndex.data(Qt::DecorationRole).value<QIcon>().pixmap(16, 16);
    require(!rootPixmap.isNull() && !dependencyPixmap.isNull(),
            "The dependency tree module icon is missing");
    require(rootPixmap.toImage() != dependencyPixmap.toImage(),
            "The executable and DLL modules use the same icon");

    tree->setCurrentIndex(rootIndex);
    QApplication::processEvents();
    require(emittedModule == &root && selector.selectedModule() == &root && selector.isVisible(),
            "Single-clicking the root module did not switch the active module");
}

void testHeadersFollowActiveModule() {
    QTemporaryDir temporary;
    require(temporary.isValid(), "Temporary directory failed");
    const QDir dir(temporary.path());
    DependencyTests::writePe(dir, QStringLiteral("headers.exe"), {QStringLiteral("a.dll")});
    QByteArray dependencyBytes = DependencyTests::makePe();
    DependencyTests::put(dependencyBytes, 0x88, quint32(0x12345678));
    DependencyTests::writeFile(dir.filePath(QStringLiteral("a.dll")), dependencyBytes);
    const QString path = dir.filePath(QStringLiteral("headers.exe"));

    auto document = std::make_unique<Document>(path, FileLocatorOptions{}, [](Document& value) {
        return std::make_unique<PeEditor>(value);
    });
    require(document->editor() && document->editor()->views().size() == 6,
            "The editor views were not attached");
    auto* headers = dynamic_cast<HeadersEditorView*>(document->editor()->views().front().get());
    require(headers != nullptr, "The first editor view is not the headers view");
    QWidget* content = headers->contentWidget();
    auto* fileTable = content->findChild<QTableWidget*>(QStringLiteral("fileHeaderTable"));
    require(fileTable && fileTable->item(2, 1)->text() == QStringLiteral("0x00000000"),
            "The headers view did not start with the root module");

    const ModuleNode* dependency = nullptr;
    for (const DependencyEdge& edge : document->graph().root().dependencies()) {
        if (edge.module) {
            dependency = edge.module;
            break;
        }
    }
    require(dependency != nullptr, "The headers fixture dependency was not resolved");
    document->setActiveModule(dependency);
    QApplication::processEvents();
    require(fileTable->item(2, 1)->text() == QStringLiteral("0x12345678"),
            "The headers view did not follow the active module");
}

void testAboutDialog() {
    AboutDialog dialog;
    auto* logo = dialog.findChild<QLabel*>(QStringLiteral("aboutLogo"));
    auto* title = dialog.findChild<QLabel*>(QStringLiteral("aboutTitle"));
    auto* version = dialog.findChild<QLabel*>(QStringLiteral("aboutVersion"));
    auto* buildTime = dialog.findChild<QLabel*>(QStringLiteral("aboutBuildTime"));
    auto* github = dialog.findChild<QLabel*>(QStringLiteral("aboutGithub"));
    require(logo && logo->pixmap() && !logo->pixmap()->isNull(),
            "The About dialog logo is missing");
    require(title && title->text() == QStringLiteral("PeViewer"),
            "The About dialog title is missing");
    require(version && version->text().contains(QStringLiteral(PEVIEWER_VERSION)),
            "The About dialog version is missing");
    require(buildTime && buildTime->text().contains(QStringLiteral("Build time:")),
            "The About dialog build time is missing");
    require(github && github->text().contains(QStringLiteral("github.com/ldoublej/PeViewer")),
            "The About dialog GitHub address is missing");
}

void testLanguageSwitching() {
    QSettings().setValue(QStringLiteral("ui/language"), QStringLiteral("en"));
    {
        LanguageManager languages;
        require(languages.language() == QStringLiteral("en"), "English preference not loaded");
        PeViewer window(languages);
        auto* languagePanel = window.findChild<SARibbonPanel*>(QStringLiteral("ribbonLanguage"));
        auto* applicationButton =
            window.findChild<SARibbonApplicationButton*>(QStringLiteral("ribbonApplicationButton"));
        auto* fileMenu = window.findChild<SARibbonMenu*>(QStringLiteral("ribbonFileMenu"));
        auto* openAction = window.findChild<QAction*>(QStringLiteral("actionOpen"));
        auto* closeAction = window.findChild<QAction*>(QStringLiteral("actionClose"));
        auto* home = window.findChild<SARibbonCategory*>(QStringLiteral("ribbonHome"));
        auto* documentCombo = window.findChild<QComboBox*>(QStringLiteral("documentCombo"));
        auto* english = window.findChild<QAction*>(QStringLiteral("actionEnglish"));
        auto* chinese = window.findChild<QAction*>(QStringLiteral("actionSimplifiedChinese"));
        auto* aboutButton = window.findChild<QPushButton*>(QStringLiteral("homeAboutButton"));
        auto* aboutAction = window.findChild<QAction*>(QStringLiteral("actionAbout"));
        auto* helpPanel = window.findChild<SARibbonPanel*>(QStringLiteral("ribbonHelp"));
        require(languagePanel && applicationButton && fileMenu && openAction && closeAction &&
                    home && documentCombo && english && chinese && aboutButton && aboutAction &&
                    helpPanel && window.menuWidget() == window.ribbonBar(),
                "Ribbon is incomplete or not installed as the menu widget");
        require(aboutButton->text() == QStringLiteral("About...") &&
                    aboutAction->text() == QStringLiteral("About") &&
                    helpPanel->panelName() == QStringLiteral("Help") &&
                    helpPanel->actionToRibbonToolButton(aboutAction) &&
                    SARibbonPanel::getActionRowProportionProperty(aboutAction) ==
                        SARibbonPanelItem::Large,
                "English About button or Ribbon action is incorrect");
        require(applicationButton->menu() == fileMenu && fileMenu->actions().contains(openAction) &&
                    fileMenu->actions().contains(closeAction) &&
                    !window.findChild<SARibbonPanel*>(QStringLiteral("ribbonFile")),
                "File actions are not in the application button menu");
        require(applicationButton->text() == QStringLiteral("File") &&
                    applicationButton->popupMode() == QToolButton::InstantPopup,
                "English file menu is incorrect");
        const auto menuBars = window.findChildren<QMenuBar*>();
        require(menuBars.size() == 1 && menuBars.first() == window.ribbonBar() &&
                    QFile::exists(QStringLiteral(":/SARibbonTheme/resource/theme-base.qss")),
                "Traditional menu bar remains or static Ribbon resources are missing");
        require(languagePanel->actionToRibbonToolButton(english) &&
                    languagePanel->actionToRibbonToolButton(chinese),
                "Language actions are missing from the Ribbon");
        require(home->categoryName() == QStringLiteral("Home") &&
                    applicationButton->text() == QStringLiteral("File") &&
                    languagePanel->panelName() == QStringLiteral("Language"),
                "English Ribbon labels are incorrect");
        require(documentCombo->accessibleName() == QStringLiteral("Document") &&
                    documentCombo->lineEdit()->placeholderText() ==
                        QStringLiteral("Search documents..."),
                "English document selector is incorrect");
        require(window.statusBar()->currentMessage() == QStringLiteral("Ready"),
                "English status is incorrect");
        require(english->isChecked() && !chinese->isChecked(), "English selection is incorrect");

        chinese->trigger();
        QApplication::processEvents();
        require(languages.language() == QStringLiteral("zh_CN"),
                "Chinese action did not switch language");
        require(home->categoryName() == QStringLiteral("主页") &&
                    applicationButton->text() == QStringLiteral("文件") &&
                    openAction->text() == QStringLiteral("打开") &&
                    closeAction->text() == QStringLiteral("关闭") &&
                    languagePanel->panelName() == QStringLiteral("语言"),
                "Ribbon labels were not retranslated");
        require(documentCombo->accessibleName() == QStringLiteral("文档") &&
                    documentCombo->lineEdit()->placeholderText() == QStringLiteral("搜索文档...") &&
                    aboutButton->text() == QStringLiteral("关于...") &&
                    aboutAction->text() == QStringLiteral("关于") &&
                    helpPanel->panelName() == QStringLiteral("帮助"),
                "Document selector or About button was not retranslated");
        require(window.statusBar()->currentMessage() == QStringLiteral("就绪"),
                "C++ text was not retranslated");
        require(chinese->isChecked() && !english->isChecked(), "Chinese selection is incorrect");

        english->trigger();
        QApplication::processEvents();
        require(languagePanel->panelName() == QStringLiteral("Language") &&
                    aboutButton->text() == QStringLiteral("About...") &&
                    aboutAction->text() == QStringLiteral("About") &&
                    helpPanel->panelName() == QStringLiteral("Help"),
                "Switching back to English failed");
        require(window.statusBar()->currentMessage() == QStringLiteral("Ready"),
                "English status was not restored");

        chinese->trigger();
        QApplication::processEvents();
        require(!languages.setLanguage(QStringLiteral("unsupported")),
                "Unsupported language accepted");
        require(languages.language() == QStringLiteral("zh_CN"),
                "Invalid language changed selection");
        require(languagePanel->panelName() == QStringLiteral("语言"),
                "Invalid language replaced translation");
        require(
            QSettings().value(QStringLiteral("ui/language")).toString() == QStringLiteral("zh_CN"),
            "Language preference was not saved");
    }

    {
        LanguageManager languages;
        PeViewer window(languages);
        require(languages.language() == QStringLiteral("zh_CN"),
                "Saved Chinese preference not restored");
        require(window.statusBar()->currentMessage() == QStringLiteral("就绪"),
                "Translation not loaded before window creation");
    }

    QSettings().setValue(QStringLiteral("ui/language"), QStringLiteral("unsupported"));
    LanguageManager fallback;
    const QString expected = QLocale::system().language() == QLocale::Chinese
                                 ? QStringLiteral("zh_CN")
                                 : QStringLiteral("en");
    require(fallback.language() == expected,
            "Invalid preference did not fall back to system language");

    QSettings().remove(QStringLiteral("ui/language"));
}

void pressKey(QWidget* widget, int key, const QString& text = QString()) {
    QKeyEvent press(QEvent::KeyPress, key, Qt::NoModifier, text);
    QApplication::sendEvent(widget, &press);
    QKeyEvent release(QEvent::KeyRelease, key, Qt::NoModifier, text);
    QApplication::sendEvent(widget, &release);
    QApplication::processEvents();
}

void selectDocument(QComboBox* combo, int row) {
    combo->showPopup();
    combo->view()->setCurrentIndex(combo->model()->index(row, 0));
    pressKey(combo->view(), Qt::Key_Return);
}

void searchDocuments(QComboBox* combo, const QString& query) {
    combo->setFocus();
    QApplication::processEvents();
    combo->lineEdit()->selectAll();
    pressKey(combo->lineEdit(), 0, query);
}

bool displayShowsIdentity(PeViewer& window, const QString& identity) {
    // The headers view is first, so switch to the dependency view to compare the
    // displayed module's identity before checking the visible page.
    auto* ribbon = window.ribbonBar();
    auto* page = window.findChild<SARibbonCategory*>(QStringLiteral("editorView/dependency-tree"));
    auto* stack = window.findChild<QStackedWidget*>(QStringLiteral("viewStack"));
    if (!ribbon || !page || !stack) {
        return false;
    }
    ribbon->setCurrentIndex(ribbon->categoryIndex(page));
    QApplication::processEvents();
    QWidget* current = stack->currentWidget();
    auto* tree =
        current ? current->findChild<QTreeView*>(QStringLiteral("dependencyTreeView")) : nullptr;
    return tree && tree->model() && tree->model()->index(0, 2).data().toString() == identity;
}

void testDocumentSelector() {
    QTemporaryDir temporary;
    require(temporary.isValid(), "Temporary directory failed");
    const QDir firstDir(temporary.path() + QStringLiteral("/left&part"));
    const QDir secondDir(temporary.path() + QStringLiteral("/right"));
    DependencyTests::writePe(firstDir, QStringLiteral("app.exe"));
    DependencyTests::writePe(secondDir, QStringLiteral("app.exe"));
    const QString firstPath = firstDir.filePath(QStringLiteral("app.exe"));
    const QString secondPath = secondDir.filePath(QStringLiteral("app.exe"));
    const QString firstIdentity = FileModuleLocator::fileIdentity(firstPath);
    const QString secondIdentity = FileModuleLocator::fileIdentity(secondPath);

    QSettings().setValue(QStringLiteral("ui/language"), QStringLiteral("en"));
    LanguageManager languages;
    PeViewer window(languages);
    window.show();
    QApplication::processEvents();
    auto* manager = DocumentManager::instance();
    auto* combo = window.findChild<QComboBox*>(QStringLiteral("documentCombo"));
    auto* stack = window.findChild<QStackedWidget*>(QStringLiteral("viewStack"));
    auto* homePage = window.findChild<QWidget*>(QStringLiteral("homePage"));
    auto* closeAction = window.findChild<QAction*>(QStringLiteral("actionClose"));
    auto* fileMenu = window.findChild<SARibbonMenu*>(QStringLiteral("ribbonFileMenu"));
    auto* fileButton =
        window.findChild<SARibbonApplicationButton*>(QStringLiteral("ribbonApplicationButton"));
    require(combo && stack && homePage && closeAction && fileMenu && fileButton &&
                fileMenu->actions().contains(closeAction),
            "Document selector, view stack or file menu is missing");
    require(
        fileButton->width() - fileButton->fontMetrics().horizontalAdvance(fileButton->text()) <= 40,
        "File button is much wider than its text");
    require(combo->parentWidget() == window.ribbonBar()->quickAccessBar(),
            "Document selector is not in the title bar");
    const QPoint comboTop = combo->mapTo(window.ribbonBar(), QPoint());
    require(
        comboTop.y() >= 0 && comboTop.y() + combo->height() <= window.ribbonBar()->titleBarHeight(),
        "Document selector extends outside the title bar");
    require(combo->count() == 0 && combo->currentIndex() == -1 && !combo->isEnabled() &&
                !closeAction->isEnabled(),
            "Empty document controls are enabled or selected");
    require(stack->currentWidget() == homePage, "Empty window does not show the home page");

    Document* first = manager->open(firstPath, DocumentManager::OpenMode::OpenOnly);
    require(combo->isEnabled() && combo->count() == 1 && combo->currentIndex() == -1 &&
                combo->currentText().isEmpty() && !closeAction->isEnabled() &&
                stack->currentWidget() == homePage,
            "OpenOnly selected or displayed a document");
    require(combo->itemData(0).toString() == firstPath &&
                combo->itemText(0) == QDir::toNativeSeparators(firstPath),
            "Document path is missing or its ampersand was changed");
    selectDocument(combo, 0);
    require(manager->current() == first && combo->currentData().toString() == firstPath &&
                closeAction->isEnabled() && displayShowsIdentity(window, firstIdentity),
            "Selecting a document did not activate and display it");
    require(window.statusBar()->currentMessage() == QStringLiteral("Loaded app.exe: 1 modules"),
            "Document activation did not update the status");

    Document* second = manager->open(secondPath);
    require(combo->count() == 2 && combo->currentData().toString() == secondPath &&
                combo->itemText(0) != combo->itemText(1) &&
                displayShowsIdentity(window, secondIdentity),
            "Documents with the same filename cannot be distinguished");
    searchDocuments(combo, QStringLiteral("LEFT&PART"));
    auto* completer = combo->completer();
    require(manager->current() == second && completer->completionCount() == 1 &&
                completer->popup()->isVisible(),
            "Typing did not filter paths without switching documents");
    completer->popup()->setCurrentIndex(completer->completionModel()->index(0, 0));
    pressKey(completer->popup(), Qt::Key_Return);
    require(manager->current() == first && combo->currentData().toString() == firstPath &&
                combo->currentText() == QDir::toNativeSeparators(firstPath) &&
                displayShowsIdentity(window, firstIdentity),
            "Selecting a filtered result did not activate the correct document");
    searchDocuments(combo, QStringLiteral("RIGHT"));
    require(completer->completionCount() == 1, "Second document did not match the query");
    completer->popup()->setCurrentIndex(completer->completionModel()->index(0, 0));
    pressKey(completer->popup(), Qt::Key_Return);
    require(manager->current() == second && combo->currentData().toString() == secondPath,
            "Filtered row zero was not mapped to the correct source document");
    manager->activate(first);

    searchDocuments(combo, QStringLiteral("APP.EXE"));
    require(completer->completionCount() == 2,
            "Filename search did not include all matching documents");
    pressKey(completer->popup(), Qt::Key_Escape);
    require(!completer->popup()->isVisible() && manager->current() == first &&
                combo->currentText() == QDir::toNativeSeparators(firstPath),
            "Escape did not cancel search and restore the active document");
    searchDocuments(combo, QStringLiteral("missing-document"));
    require(completer->completionCount() == 0 && manager->current() == first,
            "An unmatched query changed the current document");
    pressKey(combo->lineEdit(), Qt::Key_Return);
    require(combo->count() == 2 && combo->currentText() == QDir::toNativeSeparators(firstPath),
            "Invalid input inserted a document or left stale text");
    searchDocuments(combo, QStringLiteral("left"));
    // An outside click dismisses the native popup before focus moves to the page.
    completer->popup()->hide();
    QWidget* activePage = stack->currentWidget();
    require(activePage != nullptr, "Active document page is missing");
    activePage->setFocus();
    QApplication::processEvents();
    require(
        manager->current() == first && combo->currentText() == QDir::toNativeSeparators(firstPath),
        "Leaving the search field did not restore the current document");
    manager->open(firstPath);
    require(combo->count() == 2, "Reopening a document duplicated its item");

    {
        PeViewer otherWindow(languages);
        auto* otherCombo = otherWindow.findChild<QComboBox*>(QStringLiteral("documentCombo"));
        auto* otherStack = otherWindow.findChild<QStackedWidget*>(QStringLiteral("viewStack"));
        require(otherCombo && otherStack && otherCombo->count() == 2 &&
                    otherCombo->currentData().toString() == firstPath,
                "New window did not load existing documents");
        otherWindow.show();
        QApplication::processEvents();
        selectDocument(otherCombo, otherCombo->findData(secondPath));
        require(manager->current() == second && combo->currentData().toString() == secondPath,
                "Document activation was not synchronized between windows");
    }

    require(languages.setLanguage(QStringLiteral("zh_CN")), "Could not switch to Chinese");
    QApplication::processEvents();
    require(combo->lineEdit()->placeholderText() == QStringLiteral("搜索文档...") &&
                combo->currentData().toString() == secondPath &&
                window.statusBar()->currentMessage() == QStringLiteral("已加载 app.exe：1 个模块"),
            "Language switching lost the active document or its translated status");
    closeAction->trigger();
    require(manager->current() == first && combo->count() == 1 &&
                combo->currentData().toString() == firstPath && closeAction->isEnabled() &&
                displayShowsIdentity(window, firstIdentity),
            "Closing the current document did not select and display the fallback");
    second = manager->open(secondPath, DocumentManager::OpenMode::OpenOnly);
    require(combo->count() == 2 && combo->currentData().toString() == firstPath,
            "Opening an inactive document changed the selection");
    searchDocuments(combo, QStringLiteral("right"));
    require(manager->close(second) && combo->count() == 1 &&
                combo->currentData().toString() == firstPath && !completer->popup()->isVisible(),
            "Closing a search result did not clear the stale popup and preserve selection");
    manager->open(secondPath, DocumentManager::OpenMode::OpenOnly);
    manager->closeAll();
    require(combo->count() == 0 && combo->currentIndex() == -1 && combo->currentText().isEmpty() &&
                !combo->isEnabled() && !closeAction->isEnabled() &&
                stack->currentWidget() == homePage &&
                window.statusBar()->currentMessage() == QStringLiteral("就绪"),
            "Closing all documents did not clear the selector and view pages");
    manager->open(firstPath);
    closeAction->trigger();
    require(manager->empty() && combo->count() == 0 && !combo->isEnabled() &&
                !closeAction->isEnabled() && stack->currentWidget() == homePage,
            "Closing the final document did not disable document controls");
    QSettings().remove(QStringLiteral("ui/language"));
}

void testEditorViews() {
    QTemporaryDir temporary;
    require(temporary.isValid(), "Temporary directory failed");
    const QDir dir(temporary.path());
    DependencyTests::writePe(dir, QStringLiteral("editor.exe"));
    const QString path = dir.filePath(QStringLiteral("editor.exe"));

    QSettings().setValue(QStringLiteral("ui/language"), QStringLiteral("en"));
    LanguageManager languages;
    PeViewer window(languages);
    window.show();
    QApplication::processEvents();

    auto* ribbon = window.ribbonBar();
    auto* stack = window.findChild<QStackedWidget*>(QStringLiteral("viewStack"));
    auto* homePage = window.findChild<QWidget*>(QStringLiteral("homePage"));
    auto* home = window.findChild<SARibbonCategory*>(QStringLiteral("ribbonHome"));
    auto* closeAction = window.findChild<QAction*>(QStringLiteral("actionClose"));
    require(ribbon && stack && homePage && home && closeAction, "Editor host widgets are missing");
    require(window.contentsMargins() == QMargins(0, 0, 0, 0),
            "Window default margins leave a border around the Ribbon");
    require(ribbon->x() == 0 && ribbon->width() == window.width(),
            "Ribbon does not span the full window width");
    auto* ribbonBorder = window.findChild<QLabel*>(QStringLiteral("ribbonBorder"));
    require(ribbonBorder && ribbonBorder->height() == 1 &&
                ribbonBorder->width() == window.centralWidget()->width(),
            "Ribbon separator line is missing or does not span the window");
    require(ribbonBorder->y() + ribbonBorder->height() == stack->y(),
            "Ribbon separator is not directly above the central pages");
    require(stack->currentWidget() == homePage, "Home page is not shown without documents");
    require(ribbon->categoryPages().size() == 1, "Unexpected Ribbon tabs without documents");

    auto* manager = DocumentManager::instance();
    Document* document = manager->open(path);
    QApplication::processEvents();
    auto* headersPage = window.findChild<SARibbonCategory*>(QStringLiteral("editorView/headers"));
    auto* sectionsPage = window.findChild<SARibbonCategory*>(QStringLiteral("editorView/sections"));
    auto* relocationsPage =
        window.findChild<SARibbonCategory*>(QStringLiteral("editorView/relocations"));
    auto* importsPage = window.findChild<SARibbonCategory*>(QStringLiteral("editorView/imports"));
    auto* exportsPage = window.findChild<SARibbonCategory*>(QStringLiteral("editorView/exports"));
    auto* dependencyPage =
        window.findChild<SARibbonCategory*>(QStringLiteral("editorView/dependency-tree"));
    require(document && document->editor() && headersPage && sectionsPage && relocationsPage &&
                importsPage && exportsPage && dependencyPage &&
                document->editor()->views().size() == 6,
            "Opening a document did not create all editor views");
    require(ribbon->categoryPages().size() == 7, "View tabs were not added next to Home");
    require(ribbon->categoryByIndex(ribbon->currentIndex()) == headersPage,
            "The headers view is not the first selected tab");
    require(headersPage->categoryName() == QStringLiteral("Headers") &&
                sectionsPage->categoryName() == QStringLiteral("Sections") &&
                relocationsPage->categoryName() == QStringLiteral("Relocations") &&
                importsPage->categoryName() == QStringLiteral("Imports") &&
                exportsPage->categoryName() == QStringLiteral("Exports") &&
                dependencyPage->categoryName() == QStringLiteral("Dependency"),
            "View tab titles are not translated");
    require(stack->currentWidget() != homePage, "View page is not displayed");
    require(stack->count() == 7, "View pages were not added to the stack");
    require(closeAction->isEnabled(), "Close action is disabled with an open document");

    const QList<SARibbonPanel*> modulePanels =
        window.findChildren<SARibbonPanel*>(QStringLiteral("activeModulePanel"));
    auto* modulePanel = modulePanels.isEmpty() ? nullptr : modulePanels.first();
    auto* moduleAction = ActiveModuleController::instance()->action();
    require(modulePanels.size() == 6 && modulePanel &&
                modulePanel->panelName() == QStringLiteral("Module") &&
                ActiveModuleController::instance() == ActiveModuleController::instance() &&
                moduleAction->text() == QStringLiteral("Select Module...") &&
                moduleAction->isCheckable() && !moduleAction->isChecked(),
            "The shared active-module panel or action is missing");

    const auto findSelector = [&window]() -> ActiveModuleSelector* {
        if (auto* child = window.findChild<ActiveModuleSelector*>()) {
            return child;
        }
        for (QWidget* widget : QApplication::topLevelWidgets()) {
            if (auto* selector = qobject_cast<ActiveModuleSelector*>(widget)) {
                return selector;
            }
        }
        return nullptr;
    };
    moduleAction->trigger();
    QApplication::processEvents();
    auto* selector = findSelector();
    require(moduleAction->isChecked() && selector && selector->isVisible(),
            "The module action did not show the selector");
    moduleAction->trigger();
    QApplication::processEvents();
    require(!moduleAction->isChecked() && selector && !selector->isVisible(),
            "The module action did not hide the selector");
    auto* dosTable = window.findChild<QTableWidget*>(QStringLiteral("dosHeaderTable"));
    auto* fileTable = window.findChild<QTableWidget*>(QStringLiteral("fileHeaderTable"));
    auto* optionalTable = window.findChild<QTableWidget*>(QStringLiteral("optionalHeaderTable"));
    auto* sectionsTable = window.findChild<QTableWidget*>(QStringLiteral("sectionsTable"));
    auto* relocationBlocksTable =
        window.findChild<QTableWidget*>(QStringLiteral("relocationBlocksTable"));
    auto* relocationEntriesTable =
        window.findChild<QTableWidget*>(QStringLiteral("relocationEntriesTable"));
    auto* importModulesTable =
        window.findChild<QTableWidget*>(QStringLiteral("importModulesTable"));
    auto* importFunctionsTable =
        window.findChild<QTableWidget*>(QStringLiteral("importFunctionsTable"));
    auto* exportsTable = window.findChild<QTableWidget*>(QStringLiteral("exportsTable"));
    auto* importsSearch = window.findChild<QLineEdit*>(QStringLiteral("importsSearch"));
    auto* exportsSearch = window.findChild<QLineEdit*>(QStringLiteral("exportsSearch"));
    require(dosTable && fileTable && optionalTable && sectionsTable && relocationBlocksTable &&
                relocationEntriesTable && importModulesTable && importFunctionsTable &&
                exportsTable && importsSearch && exportsSearch,
            "PE header, section, relocation, import or export tables are missing");
    require(sectionsTable->rowCount() == 1 &&
                sectionsTable->item(0, 0)->text() == QStringLiteral(".idata") &&
                sectionsTable->item(0, 1)->text() == QStringLiteral("0x00001000") &&
                sectionsTable->item(0, 3)->text() == QStringLiteral("0x00000200"),
            "The sections table did not load the root module's sections");
    require(relocationBlocksTable->rowCount() == 0 && relocationEntriesTable->rowCount() == 0 &&
                importModulesTable->rowCount() == 0 && importFunctionsTable->rowCount() == 0 &&
                exportsTable->rowCount() == 0,
            "The relocation, import or export view did not start empty");
    require(
        dosTable->rowCount() == 19 && fileTable->rowCount() == 7 && optionalTable->rowCount() == 30,
        "PE header tables have unexpected row counts");
    require(dosTable->item(18, 0)->text() == QStringLiteral("e_lfanew") &&
                dosTable->item(18, 1)->text() == QStringLiteral("0x00000080"),
            "DOS header values were not loaded");
    require(fileTable->item(0, 0)->text() == QStringLiteral("Machine") &&
                fileTable->item(0, 1)->text() == QStringLiteral("0x014C"),
            "File header values were not loaded");
    require(optionalTable->item(0, 0)->text() == QStringLiteral("Magic") &&
                optionalTable->item(0, 1)->text() == QStringLiteral("0x010B"),
            "Optional header values were not loaded");

    // Home switches the central page; the view tab restores it.
    ribbon->setCurrentIndex(ribbon->categoryIndex(home));
    QApplication::processEvents();
    require(stack->currentWidget() == homePage, "Home tab did not show the home page");
    ribbon->setCurrentIndex(ribbon->categoryIndex(headersPage));
    QApplication::processEvents();
    require(stack->currentWidget() != homePage, "View tab did not restore the view page");
    require(stack->currentWidget()->findChild<QTableWidget*>(QStringLiteral("dosHeaderTable")),
            "The headers view did not restore its page");

    require(languages.setLanguage(QStringLiteral("zh_CN")), "Could not switch to Chinese");
    QApplication::processEvents();
    require(headersPage->categoryName() == QStringLiteral("头信息") &&
                sectionsPage->categoryName() == QStringLiteral("段") &&
                relocationsPage->categoryName() == QStringLiteral("重定位") &&
                importsPage->categoryName() == QStringLiteral("导入") &&
                exportsPage->categoryName() == QStringLiteral("导出") &&
                dependencyPage->categoryName() == QStringLiteral("依赖"),
            "View tabs were not retranslated");
    auto* dosSection = window.findChild<QWidget*>(QStringLiteral("dosHeaderSection"));
    auto* dosTitle =
        dosSection ? dosSection->findChild<QLabel*>(QStringLiteral("headerTableTitle")) : nullptr;
    require(
        dosTitle && dosTitle->text() == QStringLiteral("DOS 头") &&
            dosTable->horizontalHeaderItem(0)->text() == QStringLiteral("字段") &&
            sectionsTable->horizontalHeaderItem(0)->text() == QStringLiteral("名称") &&
            relocationBlocksTable->horizontalHeaderItem(0)->text() == QStringLiteral("页 RVA") &&
            importModulesTable->horizontalHeaderItem(0)->text() == QStringLiteral("模块") &&
            exportsTable->horizontalHeaderItem(0)->text() == QStringLiteral("名称") &&
            importsSearch->placeholderText() == QStringLiteral("搜索导入...") &&
            exportsSearch->placeholderText() == QStringLiteral("搜索导出...") &&
            modulePanel->panelName() == QStringLiteral("模块") &&
            ActiveModuleController::instance()->action()->text() == QStringLiteral("选择模块..."),
        "PE header, section tables or Ribbon panel were not retranslated");
    require(languages.setLanguage(QStringLiteral("en")), "Could not switch to English");
    QApplication::processEvents();
    require(headersPage->categoryName() == QStringLiteral("Headers") &&
                sectionsPage->categoryName() == QStringLiteral("Sections") &&
                relocationsPage->categoryName() == QStringLiteral("Relocations") &&
                importsPage->categoryName() == QStringLiteral("Imports") &&
                exportsPage->categoryName() == QStringLiteral("Exports") &&
                dependencyPage->categoryName() == QStringLiteral("Dependency"),
            "View tab titles were not restored");
    require(
        dosTitle->text() == QStringLiteral("DOS Header") &&
            dosTable->horizontalHeaderItem(0)->text() == QStringLiteral("Field") &&
            sectionsTable->horizontalHeaderItem(0)->text() == QStringLiteral("Name") &&
            relocationBlocksTable->horizontalHeaderItem(0)->text() == QStringLiteral("Page RVA") &&
            importModulesTable->horizontalHeaderItem(0)->text() == QStringLiteral("Module") &&
            exportsTable->horizontalHeaderItem(0)->text() == QStringLiteral("Name") &&
            importsSearch->placeholderText() == QStringLiteral("Search imports...") &&
            exportsSearch->placeholderText() == QStringLiteral("Search exports...") &&
            modulePanel->panelName() == QStringLiteral("Module") &&
            ActiveModuleController::instance()->action()->text() ==
                QStringLiteral("Select Module..."),
        "PE header and section titles were not restored");

    closeAction->trigger();
    QApplication::processEvents();
    require(manager->empty() && !closeAction->isEnabled() && stack->currentWidget() == homePage,
            "Closing the document did not return to the home page");
    require(window.ribbonBar()->categoryPages().size() == 1, "View tab was not removed");
    require(stack->count() == 1, "View page was not released with its document");
    QSettings().remove(QStringLiteral("ui/language"));
}
}  // namespace

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    Q_INIT_RESOURCE(SARibbonResource);
    QCoreApplication::setOrganizationName(QStringLiteral("PeViewerTests"));
    QCoreApplication::setApplicationName(QStringLiteral("UiTranslations"));
    QTemporaryDir settingsDirectory;
    if (!settingsDirectory.isValid()) {
        return 1;
    }
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settingsDirectory.path());
    registerPeEditorViews();

    try {
        testAboutDialog();
        testActiveModuleSelector();
        testHeadersFollowActiveModule();
        testLanguageSwitching();
        testDocumentSelector();
        testEditorViews();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}

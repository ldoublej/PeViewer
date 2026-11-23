#include "active_module_selector.h"

#include <QDialogButtonBox>
#include <QFileInfo>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

#include "dependency_graph.h"
#include "dependency_tree_widget.h"

ActiveModuleSelector::ActiveModuleSelector(QWidget* parent) : QDialog(parent) {
    setObjectName(QStringLiteral("activeModuleSelector"));
    setWindowTitle(tr("Select Active Module"));
    resize(820, 540);
    setWindowFlag(Qt::WindowContextHelpButtonHint, false);
    setWindowModality(Qt::NonModal);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(12, 12, 12, 12);
    layout->setSpacing(8);

    m_hint = new QLabel(tr("Click a module to make it the active module."), this);
    m_hint->setWordWrap(true);
    layout->addWidget(m_hint);

    m_currentLabel = new QLabel(this);
    m_currentLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    layout->addWidget(m_currentLabel);

    m_tree = new DependencyTreeWidget(this);
    m_tree->setObjectName(QStringLiteral("activeModuleTree"));
    layout->addWidget(m_tree, 1);

    m_buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    m_buttons->button(QDialogButtonBox::Close)->setText(tr("Close"));
    layout->addWidget(m_buttons);

    connect(m_buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(m_tree, &DependencyTreeWidget::moduleSelectionChanged, this,
            [this](const ModuleNode* module) {
                if (!module) {
                    return;
                }
                m_selectedModule = module;
                updateCurrentModule(*module);
                Q_EMIT moduleSelected(module);
            });
}

void ActiveModuleSelector::setContext(const DependencyGraph& graph, const ModuleNode* current) {
    m_selectedModule = nullptr;
    setWindowTitle(tr("Select Active Module"));
    m_hint->setText(tr("Click a module to make it the active module."));
    m_buttons->button(QDialogButtonBox::Close)->setText(tr("Close"));

    const ModuleNode* currentModule = current ? current : &graph.root();
    updateCurrentModule(*currentModule);
    m_tree->setGraph(&graph);
    m_tree->selectModule(currentModule);
}

void ActiveModuleSelector::updateCurrentModule(const ModuleNode& module) {
    QString currentName = QFileInfo(module.identity()).fileName();
    if (currentName.isEmpty()) {
        currentName = module.identity();
    }
    m_currentLabel->setText(tr("Current active module: %1").arg(currentName));
    m_currentLabel->setToolTip(module.identity());
}

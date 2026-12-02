#include "dependency_tree_widget.h"

#include <QAbstractItemView>
#include <QEvent>
#include <QFrame>
#include <QHeaderView>
#include <QItemSelectionModel>
#include <QModelIndexList>
#include <QQueue>
#include <QSize>
#include <QTreeView>
#include <QVBoxLayout>

#include "dependency_tree_delegate.h"
#include "dependency_tree_model.h"
#include "dependency_tree_view.h"

namespace {
QModelIndex findModuleIndexBreadthFirst(DependencyTreeModel& model, const ModuleNode* module) {
    QQueue<QModelIndex> pending;
    const int rootRows = model.rowCount(QModelIndex());
    for (int row = 0; row < rootRows; ++row) {
        pending.enqueue(model.index(row, DependencyTreeModel::ModuleColumn));
    }

    while (!pending.isEmpty()) {
        const QModelIndex index = pending.dequeue();
        if (!index.isValid()) {
            continue;
        }
        if (model.moduleFromIndex(index) == module) {
            return index;
        }
        if (model.canFetchMore(index)) {
            model.fetchMore(index);
        }
        const int rows = model.rowCount(index);
        for (int row = 0; row < rows; ++row) {
            pending.enqueue(model.index(row, DependencyTreeModel::ModuleColumn, index));
        }
    }
    return {};
}
}  // namespace

DependencyTreeWidget::DependencyTreeWidget(QWidget* parent)
    : QWidget(parent),
      m_model(new DependencyTreeModel(this)),
      m_delegate(new DependencyTreeDelegate(this)),
      m_view(new DependencyTreeView(this)) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(m_view);

    m_view->setObjectName(QStringLiteral("dependencyTreeView"));
    m_view->setModel(m_model);
    m_view->setItemDelegate(m_delegate);
    m_view->setFrameShape(QFrame::NoFrame);
    m_view->setUniformRowHeights(true);
    m_view->setAlternatingRowColors(true);
    m_view->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_view->setSelectionMode(QAbstractItemView::SingleSelection);
    m_view->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_view->setExpandsOnDoubleClick(true);
    m_view->setWordWrap(false);
    m_view->setTextElideMode(Qt::ElideRight);
    m_view->setMouseTracking(true);
    m_view->setIconSize(QSize(16, 16));
    m_view->setIndentation(14);  // Deep trees stay readable without wasting width.
    m_view->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_view->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);

    QHeaderView* header = m_view->header();
    header->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    header->setHighlightSections(false);
    header->setSectionsMovable(false);
    header->setStretchLastSection(false);
    header->setSectionResizeMode(DependencyTreeModel::ModuleColumn, QHeaderView::Interactive);
    header->setSectionResizeMode(DependencyTreeModel::StatusColumn, QHeaderView::Interactive);
    header->setSectionResizeMode(DependencyTreeModel::DetailColumn, QHeaderView::Stretch);
    header->setMinimumSectionSize(48);
    m_view->setColumnWidth(DependencyTreeModel::ModuleColumn, 300);
    m_view->setColumnWidth(DependencyTreeModel::StatusColumn, 180);

    // Thin separators under and between header sections; palette roles keep the
    // lines readable in both light and dark themes.
    header->setStyleSheet(QStringLiteral(
        "QHeaderView::section {"
        " border: none;"
        " border-bottom: 1px solid palette(mid);"
        " border-right: 1px solid palette(mid);"
        " padding: 2px 6px;"
        "}"
        "QHeaderView::section:last {"
        " border-right: none;"
        "}"));

    connect(m_view, &QTreeView::expanded, m_model, [this](const QModelIndex& index) {
        if (m_model->canFetchMore(index)) {
            m_model->fetchMore(index);
        }
    });
    connect(m_view, &QTreeView::doubleClicked, this, [this](const QModelIndex& index) {
        if (const ModuleNode* module = m_model->moduleFromIndex(index)) {
            Q_EMIT moduleActivated(module);
        }
    });
    connect(m_view->selectionModel(), &QItemSelectionModel::currentChanged, this,
            [this](const QModelIndex& current, const QModelIndex&) {
                Q_EMIT moduleSelectionChanged(m_model->moduleFromIndex(current));
            });
}

DependencyTreeWidget::~DependencyTreeWidget() = default;

void DependencyTreeWidget::setGraph(const DependencyGraph* graph) {
    m_model->setGraph(graph);
    if (!graph) {
        return;
    }
    const QModelIndex root = m_model->index(0, DependencyTreeModel::ModuleColumn);
    if (root.isValid()) {
        if (m_model->canFetchMore(root)) {
            m_model->fetchMore(root);
        }
        m_view->expand(root);
    }
    m_view->scrollToTop();
}

void DependencyTreeWidget::clear() { m_model->clear(); }

const ModuleNode* DependencyTreeWidget::currentModule() const {
    return m_model->moduleFromIndex(m_view->currentIndex());
}

bool DependencyTreeWidget::selectModule(const ModuleNode* module) {
    if (!module) {
        return false;
    }
    const QModelIndex target = findModuleIndexBreadthFirst(*m_model, module);
    if (!target.isValid()) {
        return false;
    }

    QModelIndexList path;
    for (QModelIndex index = target; index.isValid(); index = index.parent()) {
        path.prepend(index);
    }
    for (int index = 0; index + 1 < path.size(); ++index) {
        m_view->expand(path.at(index));
    }
    m_view->setCurrentIndex(target);
    m_view->scrollTo(target, QAbstractItemView::PositionAtCenter);
    return true;
}

void DependencyTreeWidget::changeEvent(QEvent* event) {
    QWidget::changeEvent(event);
    if (event->type() == QEvent::LanguageChange) {
        m_model->retranslate();
    }
}

#include "about_dialog.h"

#include <QDialogButtonBox>
#include <QFont>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QPixmap>
#include <QPushButton>
#include <QVBoxLayout>

#ifndef PEVIEWER_VERSION
#define PEVIEWER_VERSION "1.0.0"
#endif

namespace {
constexpr auto GithubUrl = "https://github.com/ldoublej/PeViewer";
}

AboutDialog::AboutDialog(QWidget* parent) : QDialog(parent) {
    setObjectName(QStringLiteral("aboutDialog"));
    setWindowTitle(tr("About PeViewer"));
    setWindowFlag(Qt::WindowContextHelpButtonHint, false);
    setMinimumWidth(520);

    auto* logo = new QLabel(this);
    logo->setObjectName(QStringLiteral("aboutLogo"));
    logo->setAlignment(Qt::AlignTop | Qt::AlignHCenter);
    const QIcon icon(QStringLiteral(":/PeViewer/resources/icons/logo.ico"));
    const QPixmap pixmap = icon.pixmap(256, 256);
    if (pixmap.isNull()) {
        logo->setText(QStringLiteral("PeViewer"));
    } else {
        logo->setPixmap(pixmap.scaled(128, 128, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    }

    auto* title = new QLabel(QStringLiteral("PeViewer"), this);
    title->setObjectName(QStringLiteral("aboutTitle"));
    QFont titleFont = title->font();
    titleFont.setBold(true);
    titleFont.setPointSize(titleFont.pointSize() + 4);
    title->setFont(titleFont);

    auto* version = new QLabel(tr("Version: %1").arg(QStringLiteral(PEVIEWER_VERSION)), this);
    version->setObjectName(QStringLiteral("aboutVersion"));

    auto* buildTime =
        new QLabel(tr("Build time: %1").arg(QStringLiteral(__DATE__ " " __TIME__)), this);
    buildTime->setObjectName(QStringLiteral("aboutBuildTime"));

    auto* github = new QLabel(this);
    github->setObjectName(QStringLiteral("aboutGithub"));
    github->setTextFormat(Qt::RichText);
    github->setOpenExternalLinks(true);
    const QString url = QString::fromLatin1(GithubUrl);
    github->setText(tr("GitHub: %1").arg(QStringLiteral("<a href=\"%1\">%1</a>").arg(url)));

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    buttons->button(QDialogButtonBox::Close)->setText(tr("Close"));
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto* infoLayout = new QVBoxLayout;
    infoLayout->setSpacing(8);
    infoLayout->addWidget(title);
    infoLayout->addWidget(version);
    infoLayout->addWidget(buildTime);
    infoLayout->addWidget(github);
    infoLayout->addStretch();
    infoLayout->addWidget(buttons, 0, Qt::AlignRight);

    auto* contentLayout = new QHBoxLayout;
    contentLayout->setSpacing(20);
    contentLayout->addWidget(logo, 0, Qt::AlignTop);
    contentLayout->addLayout(infoLayout, 1);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(20, 20, 20, 16);
    layout->addLayout(contentLayout);

    adjustSize();
}

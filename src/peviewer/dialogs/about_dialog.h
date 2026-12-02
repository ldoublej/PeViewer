#pragma once

#include <QDialog>

// Application information dialog: logo on the left, build information on the right.
class AboutDialog : public QDialog {
    Q_OBJECT

public:
    explicit AboutDialog(QWidget* parent = nullptr);
};

#pragma once
#include <QDialog>
#include "interface/rsBugShare.h"
namespace Ui { class BugShareProjectDialog; }
class BugShareProjectDialog : public QDialog
{
    Q_OBJECT
public:
    explicit BugShareProjectDialog(QWidget* parent = nullptr);
    rsbugshare::BugShareProject project() const;
    void setProject(const rsbugshare::BugShareProject& project);
private:
    Ui::BugShareProjectDialog* mUi;
};

using BugShareProjectDialog = BugShareProjectDialog;

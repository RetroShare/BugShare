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
    bool isShared() const;
    void updateChoosers();
    QString distributionError() const;

    Ui::BugShareProjectDialog* mUi;
    rsbugshare::BugShareProject mOriginal;
    bool mOwnerChosen = false; // By the user, not by the chooser itself // The project that is edited
};

using BugShareProjectDialog = BugShareProjectDialog;

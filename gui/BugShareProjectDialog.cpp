#include "BugShareProjectDialog.h"
#include "ui_BugShareProjectDialog.h"
#include <QMessageBox>
#include <QPushButton>

BugShareProjectDialog::BugShareProjectDialog(QWidget* parent)
    : QDialog(parent), mUi(new Ui::BugShareProjectDialog)
{
    mUi->setupUi(this);
    mUi->ownerChooser->loadIds(IDCHOOSER_ID_REQUIRED | IDCHOOSER_NON_ANONYMOUS, RsGxsId());
    connect(mUi->buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(mUi->buttonBox, &QDialogButtonBox::accepted, this, [this]()
    {
        if (mUi->nameEdit->text().trimmed().isEmpty() || mUi->keyEdit->text().trimmed().isEmpty())
        {
            QMessageBox::warning(this, tr("Create project"), tr("Project name and key are required."));
            return;
        }
        accept();
    });
}

rsbugshare::BugShareProject BugShareProjectDialog::project() const
{
    rsbugshare::BugShareProject result;
    result.name = mUi->nameEdit->text().trimmed().toStdString();
    result.key = mUi->keyEdit->text().trimmed().toUpper().toStdString();
    result.description = mUi->descriptionEdit->toPlainText().toStdString();
    result.publicProject = mUi->publicCheck->isChecked();
    mUi->ownerChooser->getChosenId(result.ownerId);
    return result;
}

void BugShareProjectDialog::setProject(const rsbugshare::BugShareProject& project)
{
    mUi->nameEdit->setText(QString::fromStdString(project.name));
    mUi->keyEdit->setText(QString::fromStdString(project.key));
    mUi->descriptionEdit->setPlainText(QString::fromStdString(project.description));
    mUi->publicCheck->setChecked(project.publicProject);
    mUi->ownerChooser->setChosenId(project.ownerId);
    mUi->keyEdit->setEnabled(false);
    setWindowTitle(tr("Edit project"));
    mUi->buttonBox->button(QDialogButtonBox::Ok)->setText(tr("Update project"));
}

#include "BugShareProjectDialog.h"
#include "ui_BugShareProjectDialog.h"
#include <QMessageBox>
#include <QPushButton>
#include <retroshare/rsgxscircles.h>

namespace
{
    // Selects the entry with the ID, if the list has it
    void select(QComboBox* chooser, const QString& id)
    {
        const int index = chooser->findData(id);
        if (index >= 0) chooser->setCurrentIndex(index);
    }
}

BugShareProjectDialog::BugShareProjectDialog(QWidget* parent)
    : QDialog(parent), mUi(new Ui::BugShareProjectDialog)
{
    mUi->setupUi(this);
    mUi->ownerChooser->loadIds(IDCHOOSER_ID_REQUIRED | IDCHOOSER_NON_ANONYMOUS, RsGxsId());
    mUi->circleChooser->loadCircles(RsGxsCircleId());
    mUi->nodeGroupChooser->loadGroups(0, RsNodeGroupId());
    for (QRadioButton* button : {mUi->localRadio, mUi->publicRadio, mUi->circleRadio, mUi->nodeGroupRadio}) connect(button, &QRadioButton::toggled, this, &BugShareProjectDialog::updateChoosers);
    updateChoosers();
    connect(mUi->buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(mUi->buttonBox, &QDialogButtonBox::accepted, this, [this]()
    {
        if (mUi->nameEdit->text().trimmed().isEmpty() || mUi->keyEdit->text().trimmed().isEmpty())
        {
            QMessageBox::warning(this, tr("Create project"), tr("Project name and key are required."));
            return;
        }
        const QString error = distributionError();
        if (!error.isEmpty())
        {
            QMessageBox::warning(this, tr("Create project"), error);
            return;
        }
        accept();
    });
}

// Shows only the list that belongs to the chosen distribution
void BugShareProjectDialog::updateChoosers()
{
    mUi->circleChooser->setVisible(mUi->circleRadio->isChecked());
    mUi->nodeGroupChooser->setVisible(mUi->nodeGroupRadio->isChecked());
}

QString BugShareProjectDialog::distributionError() const
{
    const rsbugshare::BugShareProject chosen = project();
    // A project that is already shared keeps its distribution
    if (!chosen.shared || mShared) return QString();
    if (chosen.ownerId.isNull()) return tr("A shared project needs an owner.");
    if (chosen.distribution == RsGxsCircleType::NODES_GROUP && chosen.nodeGroupId.isNull()) return tr("Choose the node group that receives the project.");
    if (chosen.distribution == RsGxsCircleType::EXTERNAL)
    {
        if (chosen.circleId.isNull()) return tr("Choose the circle that receives the project.");
        // RetroShare does not send what somebody outside of the circle has signed
        RsGxsCircleDetails circle;
        if (!rsGxsCircles || !rsGxsCircles->getCircleDetails(chosen.circleId, circle)) return tr("The circle is not loaded yet. Try again in a moment.");
        if (!circle.isIdInCircle(chosen.ownerId)) return tr("The owner is not a member of this circle. Choose another owner or circle.");
    }
    return QString();
}

rsbugshare::BugShareProject BugShareProjectDialog::project() const
{
    rsbugshare::BugShareProject result;
    result.name = mUi->nameEdit->text().trimmed().toStdString();
    result.key = mUi->keyEdit->text().trimmed().toUpper().toStdString();
    result.description = mUi->descriptionEdit->toPlainText().toStdString();
    result.shared = !mUi->localRadio->isChecked();
    if (mUi->circleRadio->isChecked())
    {
        result.distribution = RsGxsCircleType::EXTERNAL;
        mUi->circleChooser->getChosenCircle(result.circleId);
    }
    else if (mUi->nodeGroupRadio->isChecked())
    {
        result.distribution = RsGxsCircleType::NODES_GROUP;
        mUi->nodeGroupChooser->getChosenGroup(result.nodeGroupId);
    }
    mUi->ownerChooser->getChosenId(result.ownerId);
    return result;
}

void BugShareProjectDialog::setProject(const rsbugshare::BugShareProject& project)
{
    mUi->nameEdit->setText(QString::fromStdString(project.name));
    mUi->keyEdit->setText(QString::fromStdString(project.key));
    mUi->descriptionEdit->setPlainText(QString::fromStdString(project.description));
    if (!project.shared) mUi->localRadio->setChecked(true);
    else if (project.distribution == RsGxsCircleType::EXTERNAL) mUi->circleRadio->setChecked(true);
    else if (project.distribution == RsGxsCircleType::NODES_GROUP) mUi->nodeGroupRadio->setChecked(true);
    else mUi->publicRadio->setChecked(true);
    select(mUi->circleChooser, QString::fromStdString(project.circleId.toStdString()));
    select(mUi->nodeGroupChooser, QString::fromStdString(project.nodeGroupId.toStdString()));
    mUi->ownerChooser->setChosenId(project.ownerId);
    mUi->keyEdit->setEnabled(false);
    if (!project.groupId.isNull())
    {
        // Others already have the project and check changes against its owner
        mUi->ownerChooser->setEnabled(false);
        mShared = true;
        mUi->distributionWidget->setEnabled(false);
        mUi->distributionWidget->setToolTip(tr("The distribution of a shared project can not be changed."));
    }
    setWindowTitle(tr("Edit project"));
    mUi->buttonBox->button(QDialogButtonBox::Ok)->setText(tr("Update project"));
}

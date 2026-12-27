#include "BugShareProjectDialog.h"
#include "ui_BugShareProjectDialog.h"
#include <QMessageBox>
#include <QPushButton>
#include <retroshare/rsgxscircles.h>

namespace
{
    // Selects the entry with the ID. If the list does not have it, nothing is selected instead of something else.
    void select(QComboBox* chooser, const std::string& id)
    {
        chooser->setCurrentIndex(chooser->findData(QString::fromStdString(id)));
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
    connect(mUi->ownerChooser, QOverload<int>::of(&QComboBox::activated), this, [this]() { mOwnerChosen = true; });
    updateChoosers();
    connect(mUi->buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(mUi->buttonBox, &QDialogButtonBox::accepted, this, [this]()
    {
        if (mUi->nameEdit->text().trimmed().isEmpty() || mUi->keyEdit->text().trimmed().isEmpty())
        {
            QMessageBox::warning(this, windowTitle(), tr("Project name and key are required."));
            return;
        }
        const QString error = distributionError();
        if (!error.isEmpty())
        {
            QMessageBox::warning(this, windowTitle(), error);
            return;
        }
        accept();
    });
}

// True if others can have received the project already
bool BugShareProjectDialog::isShared() const
{
    return !mOriginal.groupId.isNull();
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
    if (!chosen.shared) return QString();
    // The other fields can be edited without the circle or the node group
    if (isShared() && mOriginal.hasSameDistribution(chosen) && mOriginal.ownerId == chosen.ownerId) return QString();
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
    // Without a selection the project keeps its circle or node group, which is missing in the list
    if (mUi->circleRadio->isChecked())
    {
        result.distribution = RsGxsCircleType::EXTERNAL;
        if (mUi->circleChooser->currentIndex() >= 0) mUi->circleChooser->getChosenCircle(result.circleId);
        else result.circleId = mOriginal.circleId;
    }
    else if (mUi->nodeGroupRadio->isChecked())
    {
        result.distribution = RsGxsCircleType::NODES_GROUP;
        if (mUi->nodeGroupChooser->currentIndex() >= 0) mUi->nodeGroupChooser->getChosenGroup(result.nodeGroupId);
        else result.nodeGroupId = mOriginal.nodeGroupId;
    }
    // The chooser loads the identities later and shows another one if the owner is missing
    if (isShared() && !mOwnerChosen) result.ownerId = mOriginal.ownerId;
    else mUi->ownerChooser->getChosenId(result.ownerId);
    return result;
}

void BugShareProjectDialog::setProject(const rsbugshare::BugShareProject& project)
{
    mOriginal = project;
    mUi->nameEdit->setText(QString::fromStdString(project.name));
    mUi->keyEdit->setText(QString::fromStdString(project.key));
    mUi->descriptionEdit->setPlainText(QString::fromStdString(project.description));
    if (!project.shared) mUi->localRadio->setChecked(true);
    else if (project.distribution == RsGxsCircleType::EXTERNAL) mUi->circleRadio->setChecked(true);
    else if (project.distribution == RsGxsCircleType::NODES_GROUP) mUi->nodeGroupRadio->setChecked(true);
    else mUi->publicRadio->setChecked(true);
    if (!project.circleId.isNull()) select(mUi->circleChooser, project.circleId.toStdString());
    if (!project.nodeGroupId.isNull()) select(mUi->nodeGroupChooser, project.nodeGroupId.toStdString());
    mUi->ownerChooser->loadIds(IDCHOOSER_ID_REQUIRED | IDCHOOSER_NON_ANONYMOUS, project.ownerId);
    mUi->ownerChooser->setChosenId(project.ownerId);
    mUi->keyEdit->setEnabled(false);
    // Others already have the project
    if (isShared()) mUi->localRadio->hide();
    setWindowTitle(tr("Edit project"));
    mUi->buttonBox->button(QDialogButtonBox::Ok)->setText(tr("Update project"));
}

!include("../Common/retroshare_plugin.pri"): error("Could not include file ../Common/retroshare_plugin.pri")

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets
CONFIG += c++17
DESTDIR = lib
TARGET = BugShare

INCLUDEPATH += ../../retroshare-gui/src/retroshare-gui ../../libretroshare/src . $$PWD

SOURCES = BugSharePlugin.cpp gui/BugSharePage.cpp BugShareActivity.cpp BugShareFile.cpp BugShareIssue.cpp BugShareSharing.cpp BugShareStore.cpp gui/BugShareActivityView.cpp gui/BugShareAssigneeChooser.cpp gui/BugShareAvatars.cpp gui/BugShareBoard.cpp gui/BugShareDateChooser.cpp gui/BugShareEpicChooser.cpp gui/BugShareIndicators.cpp gui/BugShareIssueDialog.cpp gui/BugShareIssuePanel.cpp gui/BugShareIssueWindow.cpp gui/BugShareLabelChooser.cpp gui/BugShareLabels.cpp gui/BugShareNavigation.cpp gui/BugShareExchange.cpp gui/BugShareNoticeBar.cpp gui/BugSharePopup.cpp gui/BugShareProjectDialog.cpp gui/BugShareStatusColorsDialog.cpp gui/BugShareTimeline.cpp gui/BugShareUserNotify.cpp \
          services/rsBugShareItems.cpp \
          services/p3BugShare.cpp
HEADERS = BugSharePlugin.h gui/BugSharePage.h BugShareActivity.h BugShareFile.h BugShareIssue.h BugShareSharing.h BugShareStore.h gui/BugShareActivityView.h gui/BugShareAssigneeChooser.h gui/BugShareAvatars.h gui/BugShareBoard.h gui/BugShareColors.h gui/BugShareDateChooser.h gui/BugShareEpicChooser.h gui/BugShareIndicators.h gui/BugShareIssueDialog.h gui/BugShareIssuePanel.h gui/BugShareIssueWindow.h gui/BugShareLabelChooser.h gui/BugShareLabels.h gui/BugShareNavigation.h gui/BugShareExchange.h gui/BugShareNoticeBar.h gui/BugSharePopup.h gui/BugShareProjectDialog.h gui/BugShareStatusColorsDialog.h gui/BugShareTimeline.h gui/BugShareUserNotify.h \
          interface/rsBugShare.h services/rsBugShareItems.h services/p3BugShare.h
FORMS = gui/BugSharePage.ui gui/BugShareIssueDialog.ui gui/BugShareIssuePanel.ui gui/BugShareProjectDialog.ui
RESOURCES = BugShare_images.qrc

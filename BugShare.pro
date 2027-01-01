!include("../Common/retroshare_plugin.pri"): error("Could not include file ../Common/retroshare_plugin.pri")

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets
CONFIG += c++17
DESTDIR = lib
TARGET = BugShare

INCLUDEPATH += ../../retroshare-gui/src/retroshare-gui ../../libretroshare/src . $$PWD

# Version numbers are in bugshare_version.h.in; the git commit is read here.
BUGSHARE_GIT_REV = 0000000
exists($$PWD/.git/HEAD) {
    BUGSHARE_GIT_SHA = $$cat($$PWD/.git/HEAD)
    contains(BUGSHARE_GIT_SHA, "ref:"): BUGSHARE_GIT_SHA = $$cat($$PWD/.git/$$last(BUGSHARE_GIT_SHA))
    !isEmpty(BUGSHARE_GIT_SHA): BUGSHARE_GIT_REV = $$str_member($$BUGSHARE_GIT_SHA, 0, 6)
    # re-run qmake on the next "make" after a commit, pull or checkout
    QMAKE_INTERNAL_INCLUDED_FILES += $$PWD/.git/HEAD $$PWD/.git/logs/HEAD
}
QMAKE_SUBSTITUTES += bugshare_version.h.in
INCLUDEPATH += $$OUT_PWD

SOURCES = BugSharePlugin.cpp \
          BugShareActivity.cpp \
          BugShareFile.cpp \
          BugShareIssue.cpp \
          BugShareSharing.cpp \
          BugShareStore.cpp \
          services/p3BugShare.cpp \
          services/rsBugShareItems.cpp \
          gui/BugSharePage.cpp \
          gui/BugShareActivityView.cpp \
          gui/BugShareAssigneeChooser.cpp \
          gui/BugShareAvatars.cpp \
          gui/BugShareBoard.cpp \
          gui/BugShareCodeView.cpp \
          gui/BugShareCommitGraph.cpp \
          gui/BugShareDateChooser.cpp \
          gui/BugShareEpicChooser.cpp \
          gui/BugShareExchange.cpp \
          gui/BugShareIndicators.cpp \
          gui/BugShareIssueDialog.cpp \
          gui/BugShareIssuePanel.cpp \
          gui/BugShareIssueWindow.cpp \
          gui/BugShareLabelChooser.cpp \
          gui/BugShareLabels.cpp \
          gui/BugShareLink.cpp \
          gui/BugShareNavigation.cpp \
          gui/BugShareNoticeBar.cpp \
          gui/BugSharePopup.cpp \
          gui/BugShareProjectDialog.cpp \
          gui/BugShareRepositories.cpp \
          gui/BugShareSettingsDialog.cpp \
          gui/BugShareStatusColorsDialog.cpp \
          gui/BugShareTimeline.cpp \
          gui/BugShareUserNotify.cpp

HEADERS = BugSharePlugin.h \
          BugShareActivity.h \
          BugShareFile.h \
          BugShareIssue.h \
          BugShareSharing.h \
          BugShareStore.h \
          interface/rsBugShare.h \
          services/p3BugShare.h \
          services/rsBugShareItems.h \
          gui/BugSharePage.h \
          gui/BugShareActivityView.h \
          gui/BugShareAssigneeChooser.h \
          gui/BugShareAvatars.h \
          gui/BugShareBoard.h \
          gui/BugShareCodeView.h \
          gui/BugShareColors.h \
          gui/BugShareCommitGraph.h \
          gui/BugShareDateChooser.h \
          gui/BugShareEpicChooser.h \
          gui/BugShareExchange.h \
          gui/BugShareIndicators.h \
          gui/BugShareIssueDialog.h \
          gui/BugShareIssuePanel.h \
          gui/BugShareIssueWindow.h \
          gui/BugShareLabelChooser.h \
          gui/BugShareLabels.h \
          gui/BugShareLink.h \
          gui/BugShareNavigation.h \
          gui/BugShareNoticeBar.h \
          gui/BugSharePopup.h \
          gui/BugShareProjectDialog.h \
          gui/BugShareRepositories.h \
          gui/BugShareSettings.h \
          gui/BugShareSettingsDialog.h \
          gui/BugShareStatusColorsDialog.h \
          gui/BugShareTimeline.h \
          gui/BugShareUserNotify.h

FORMS = gui/BugSharePage.ui \
        gui/BugShareIssueDialog.ui \
        gui/BugShareIssuePanel.ui \
        gui/BugShareProjectDialog.ui

RESOURCES = BugShare_images.qrc

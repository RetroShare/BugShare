/*******************************************************************************
 * BugSharePlugin.cpp                                                          *
 *                                                                             *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 *                                                                             *
 * This program is free software: you can redistribute it and/or modify        *
 * it under the terms of the GNU Affero General Public License as published    *
 * by the Free Software Foundation, either version 3 of the License, or        *
 * (at your option) any later version.                                         *
 *******************************************************************************/
#include "BugSharePlugin.h"
#include "gui/BugSharePage.h"
#include "services/p3BugShare.h"
#include <gxs/rsdataservice.h>
#include <gxs/rsgxsnetservice.h>
#include <util/rsdir.h>
#include <retroshare/rsinit.h>
#include <retroshare/rsreputations.h>
#include <QApplication>
#include <QMessageBox>
#include <QIcon>
#include <cstdlib>

extern "C"
{
    void *RETROSHARE_PLUGIN_provide()
    {
        static BugSharePlugin p;
        return &p;
    }
    uint32_t RETROSHARE_PLUGIN_revision = 0;
    uint32_t RETROSHARE_PLUGIN_api = RS_PLUGIN_API_VERSION;
}
BugSharePlugin::BugSharePlugin():mPage(nullptr),mIcon(nullptr),mBugShare(nullptr),mNetwork(nullptr),mNxsMgr(nullptr),mGixs(nullptr),mReputations(nullptr),mCircles(nullptr),mIds(nullptr),mPgp(nullptr){ Q_INIT_RESOURCE(BugShare_images); }
void BugSharePlugin::setInterfaces(RsPlugInInterfaces& interfaces)
{
    mNxsMgr = interfaces.mRsNxsNetMgr; mGixs = interfaces.mGxsIdService; mReputations = interfaces.mReputations; mCircles = interfaces.mGxsCirlces; mIds = interfaces.mGxsIdService; mPgp = interfaces.mPgpAuxUtils; mGxsDir = interfaces.mGxsDir;
}
void BugSharePlugin::getPluginVersion(int& a,int& b,int& c,int& d)const{a=0;b=1;c=0;d=0;}
uint16_t BugSharePlugin::rs_service_id()const{return rsbugshare::RS_SERVICE_TYPE_BUGSHARE;}
p3Service* BugSharePlugin::p3_service() const
{
    if (mBugShare) return mNetwork;
    std::string directory = mGxsDir.empty() ? RsAccounts::AccountDirectory() + "/gxs" : mGxsDir;
    RsDirUtil::checkCreateDirectory(directory);
    RsGeneralDataService* data = new RsDataService(directory + "/", "bugshare_db", rsbugshare::RS_SERVICE_TYPE_BUGSHARE, nullptr, "");
    mBugShare = new rsbugshare::p3BugShare(data, nullptr, mGixs);
    mNetwork = new RsGxsNetService(rsbugshare::RS_SERVICE_TYPE_BUGSHARE, data, mNxsMgr, mBugShare, mBugShare->getServiceInfo(), dynamic_cast<RsGixsReputation*>(mReputations), mCircles, mIds, mPgp);
    mBugShare->setNetworkExchangeService(mNetwork); mBugShare->start("BugShare"); mNetwork->start("BugShare network");
    return mNetwork;
}
p3Config* BugSharePlugin::p3_config() const
{
    return nullptr;
}
void BugSharePlugin::stop()
{
    if (mNetwork) mNetwork->fullstop();
    if (mBugShare) mBugShare->fullstop();
}
QIcon *BugSharePlugin::qt_icon()const{if(!mIcon)mIcon=new QIcon(":/bugshare/gui/images/bugshare-plugin-logo.png");return mIcon;}
MainPage *BugSharePlugin::qt_page()const{if(!mPage)mPage=new BugSharePage();return mPage;}
QDialog *BugSharePlugin::qt_about_page()const{auto *b=new QMessageBox; b->setWindowTitle("BugShare");b->setText("RetroShare BugShare\nDecentralized bug tracking for your RetroShare profile.");return b;}

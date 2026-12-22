/*******************************************************************************
 * BugSharePlugin.h                                                            *
 * Copyright (C) 2026 RetroShare Team <retroshare.project@gmail.com>           *
 * This program is free software: you can redistribute it and/or modify it     *
 * under the terms of the GNU Affero General Public License as published by    *
 * the Free Software Foundation, either version 3 of the License, or any later *
 * version.                                                                     *
 *******************************************************************************/
#ifndef RETROSHARE_BUGSHARE_PLUGIN_H
#define RETROSHARE_BUGSHARE_PLUGIN_H

#include <retroshare/rsplugin.h>
#include "interface/rsBugShare.h"
#include "services/p3BugShare.h"
#include <gxs/rsgixs.h>

class BugSharePlugin : public RsPlugin
{
public:
	BugSharePlugin();
	void setInterfaces(RsPlugInInterfaces&) override;
	void getPluginVersion(int&, int&, int&, int&) const override;
	p3Service *p3_service() const override;
	p3Config *p3_config() const override;
	std::string configurationFileName() const override { return "bugshare.cfg"; }
	uint16_t rs_service_id() const override;
	void setPlugInHandler(RsPluginHandler*) override {}
	void stop() override;
	QIcon *qt_icon() const override;
	MainPage *qt_page() const override;
	ConfigPage *qt_config_page() const override { return nullptr; }
	QDialog *qt_about_page() const override;
	std::string getShortPluginDescription() const override { return "Decentralized bug tracking for RetroShare"; }
	std::string getPluginName() const override { return "BugShare"; }
	QTranslator *qt_translator(QApplication*, const QString&, const QString&) const override { return nullptr; }
	void qt_sound_events(SoundEvents&) const override {}
private:
	mutable class BugSharePage *mPage;
	mutable QIcon *mIcon;
	mutable rsbugshare::p3BugShare *mBugShare;
	mutable class RsGxsNetService *mNetwork;
	RsNxsNetMgr* mNxsMgr;
	RsGixs* mGixs;
	RsReputations* mReputations;
	RsGcxs* mCircles;
	RsGxsIdExchange* mIds;
	PgpAuxUtils* mPgp;
	std::string mGxsDir;
};

#endif

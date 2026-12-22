/****************************************************************************
 * [RA] New file.
 *
 * RetroAchievements settings: the PC running xeRAbora, and the game list.
 ***************************************************************************/
#include <string.h>
#include "RetroAchievementsSM.hpp"
#include "settings/CSettings.h"
#include "prompts/PromptWindows.h"
#include "prompts/ProgressWindow.h"
#include "network/networkops.h"
#include "language/gettext.h"
#include "wiira/wiira.h"
#include "wiira/ratitles.h"

static const char * OnOffText[] =
{
	trNOOP( "OFF" ),
	trNOOP( "ON" )
};

static const char * TitlesText[] =
{
	trNOOP( "OFF" ),
	trNOOP( "Progress" ),
	trNOOP( "Titles and progress" )
};

RetroAchievementsSM::RetroAchievementsSM()
	: SettingsMenu(tr("RetroAchievements"), &GuiOptions, MENU_NONE)
{
	int Idx = 0;
	Options->SetName(Idx++, "%s", tr( "RetroAchievements" ));
	Options->SetName(Idx++, "%s", tr( "PC address" ));
	Options->SetName(Idx++, "%s", tr( "Find my PC now" ));
	Options->SetName(Idx++, "%s", tr( "Find it at start-up" ));
	Options->SetName(Idx++, "%s", tr( "In the game list" ));

	SetOptionValues();
}

void RetroAchievementsSM::SetOptionValues()
{
	int Idx = 0;

	//! RetroAchievements
	Options->SetValue(Idx++, "%s", tr( OnOffText[Settings.RetroAchievements ? 1 : 0] ));

	//! PC address
	if (Wiira_ValidIP(Settings.RAServerIP))
	{
		if (Settings.RAServerName[0])
			Options->SetValue(Idx++, "%s (%s)", Settings.RAServerIP, Settings.RAServerName);
		else
			Options->SetValue(Idx++, "%s", Settings.RAServerIP);
	}
	else
		Options->SetValue(Idx++, "%s", tr( "Not set" ));

	//! Find my PC now
	Options->SetValue(Idx++, " ");

	//! Find it at start-up
	Options->SetValue(Idx++, "%s", tr( OnOffText[Settings.RAFindServer ? 1 : 0] ));

	//! In the game list
	Options->SetValue(Idx++, "%s", tr( TitlesText[Settings.RATitles < 0 || Settings.RATitles >= RATITLES_MAX ? 0 : Settings.RATitles] ));
}

int RetroAchievementsSM::GetMenuInternal()
{
	int ret = optionBrowser->GetClickedOption();

	if (ret < 0)
		return MENU_NONE;

	int Idx = -1;

	//! RetroAchievements
	if (ret == ++Idx)
	{
		Settings.RetroAchievements = Settings.RetroAchievements ? OFF : ON;
		if (Settings.RetroAchievements && !Wiira_ValidIP(Settings.RAServerIP))
			WindowPrompt(tr( "RetroAchievements" ), tr( "Set the address of the PC running xeRAbora, or choose Find my PC now." ), tr( "OK" ));
	}

	//! PC address
	else if (ret == ++Idx)
	{
		char entered[16];
		strlcpy(entered, Settings.RAServerIP, sizeof(entered));
		if (OnScreenNumpad(entered, sizeof(entered)))
		{
			if (entered[0] == 0)
			{
				Settings.RAServerIP[0] = 0;
				Settings.RAServerName[0] = 0;
			}
			else if (Wiira_ValidIP(entered))
			{
				strlcpy(Settings.RAServerIP, entered, sizeof(Settings.RAServerIP));
				Settings.RAServerName[0] = 0;
			}
			else
				WindowPrompt(tr( "Error:" ), tr( "That is not an address like 192.168.1.20." ), tr( "OK" ));
		}
	}

	//! Find my PC now
	else if (ret == ++Idx)
	{
		char ip[16], name[36];
		int found;

		ShowProgress(tr( "Looking for xeRAbora on the network..." ), " ", NULL, 0, 1);
		if (!IsNetworkInit())
			Initialize_Network(5);
		found = IsNetworkInit() && Wiira_FindPC(ip, name, true);
		ProgressStop();
		ProgressCancelEnable(false);

		if (!IsNetworkInit())
			WindowPrompt(tr( "Error:" ), tr( "The Wii could not get onto the network." ), tr( "OK" ));
		else if (found)
		{
			char msg[128];
			strlcpy(Settings.RAServerIP, ip, sizeof(Settings.RAServerIP));
			strlcpy(Settings.RAServerName, name, sizeof(Settings.RAServerName));
			snprintf(msg, sizeof(msg), "%s %s (%s)", tr( "xeRAbora is at" ), ip, name);
			RA_Refresh();
			WindowPrompt(tr( "Found it" ), msg, tr( "OK" ));
		}
		else
		{
			char msg[320];
			snprintf(msg, sizeof(msg), "%s\n\n(%s)", tr( "Start xeRAbora on the PC (same network as the Wii) and try again, or type its address." ), Wiira_FindReport);
			WindowPrompt(tr( "Not found" ), msg, tr( "OK" ));
		}
	}

	//! Find it at start-up
	else if (ret == ++Idx)
	{
		Settings.RAFindServer = Settings.RAFindServer ? OFF : ON;
	}

	//! In the game list
	else if (ret == ++Idx)
	{
		if (++Settings.RATitles >= RATITLES_MAX) Settings.RATitles = RATITLES_OFF;
	}

	SetOptionValues();

	return MENU_NONE;
}

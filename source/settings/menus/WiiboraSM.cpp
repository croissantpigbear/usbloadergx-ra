/****************************************************************************
 * Wiibora settings: RetroAchievements through xerabora on a PC.
 ***************************************************************************/
#include <string.h>
#include "WiiboraSM.hpp"
#include "settings/CSettings.h"
#include "prompts/PromptWindows.h"
#include "prompts/ProgressWindow.h"
#include "network/networkops.h"
#include "language/gettext.h"
#include "wiibora/wiibora.h"
#include "wiibora/ratitles.h"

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

WiiboraSM::WiiboraSM()
	: SettingsMenu(tr("RetroAchievements"), &GuiOptions, MENU_NONE)
{
	int Idx = 0;
	Options->SetName(Idx++, "%s", tr( "Wiibora" ));
	Options->SetName(Idx++, "%s", tr( "PC address" ));
	Options->SetName(Idx++, "%s", tr( "Find my PC now" ));
	Options->SetName(Idx++, "%s", tr( "Find it at start-up" ));
	Options->SetName(Idx++, "%s", tr( "In the game list" ));

	SetOptionValues();
}

void WiiboraSM::SetOptionValues()
{
	int Idx = 0;

	//! Wiibora
	Options->SetValue(Idx++, "%s", tr( OnOffText[Settings.Wiibora ? 1 : 0] ));

	//! PC address
	if (Wiibora_ValidIP(Settings.WiiboraPC))
	{
		if (Settings.WiiboraPCName[0])
			Options->SetValue(Idx++, "%s (%s)", Settings.WiiboraPC, Settings.WiiboraPCName);
		else
			Options->SetValue(Idx++, "%s", Settings.WiiboraPC);
	}
	else
		Options->SetValue(Idx++, "%s", tr( "Not set" ));

	//! Find my PC now
	Options->SetValue(Idx++, " ");

	//! Find it at start-up
	Options->SetValue(Idx++, "%s", tr( OnOffText[Settings.WiiboraFind ? 1 : 0] ));

	//! In the game list
	Options->SetValue(Idx++, "%s", tr( TitlesText[Settings.WiiboraTitles < 0 || Settings.WiiboraTitles >= RATITLES_MAX ? 0 : Settings.WiiboraTitles] ));
}

int WiiboraSM::GetMenuInternal()
{
	int ret = optionBrowser->GetClickedOption();

	if (ret < 0)
		return MENU_NONE;

	int Idx = -1;

	//! Wiibora
	if (ret == ++Idx)
	{
		Settings.Wiibora = Settings.Wiibora ? OFF : ON;
		if (Settings.Wiibora && !Wiibora_ValidIP(Settings.WiiboraPC))
			WindowPrompt(tr( "Wiibora" ), tr( "Set the address of the PC running xerabora, or choose Find my PC now." ), tr( "OK" ));
	}

	//! PC address
	else if (ret == ++Idx)
	{
		char entered[16];
		strlcpy(entered, Settings.WiiboraPC, sizeof(entered));
		if (OnScreenNumpad(entered, sizeof(entered)))
		{
			if (entered[0] == 0)
			{
				Settings.WiiboraPC[0] = 0;
				Settings.WiiboraPCName[0] = 0;
			}
			else if (Wiibora_ValidIP(entered))
			{
				strlcpy(Settings.WiiboraPC, entered, sizeof(Settings.WiiboraPC));
				Settings.WiiboraPCName[0] = 0;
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

		ShowProgress(tr( "Looking for xerabora on the network..." ), " ", NULL, 0, 1);
		if (!IsNetworkInit())
			Initialize_Network(5);
		found = IsNetworkInit() && Wiibora_FindPC(ip, name, true);
		ProgressStop();
		ProgressCancelEnable(false);

		if (!IsNetworkInit())
			WindowPrompt(tr( "Error:" ), tr( "The Wii could not get onto the network." ), tr( "OK" ));
		else if (found)
		{
			char msg[128];
			strlcpy(Settings.WiiboraPC, ip, sizeof(Settings.WiiboraPC));
			strlcpy(Settings.WiiboraPCName, name, sizeof(Settings.WiiboraPCName));
			snprintf(msg, sizeof(msg), "%s %s (%s)", tr( "xerabora is at" ), ip, name);
			RA_Refresh();
			WindowPrompt(tr( "Found it" ), msg, tr( "OK" ));
		}
		else
		{
			char msg[320];
			snprintf(msg, sizeof(msg), "%s\n\n(%s)", tr( "Start xerabora on the PC (same network as the Wii) and try again, or type its address." ), Wiibora_FindReport);
			WindowPrompt(tr( "Not found" ), msg, tr( "OK" ));
		}
	}

	//! Find it at start-up
	else if (ret == ++Idx)
	{
		Settings.WiiboraFind = Settings.WiiboraFind ? OFF : ON;
	}

	//! In the game list
	else if (ret == ++Idx)
	{
		if (++Settings.WiiboraTitles >= RATITLES_MAX) Settings.WiiboraTitles = RATITLES_OFF;
	}

	SetOptionValues();

	return MENU_NONE;
}

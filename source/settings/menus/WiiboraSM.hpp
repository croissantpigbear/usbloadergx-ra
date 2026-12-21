/****************************************************************************
 * Wiibora settings: RetroAchievements through xerabora on a PC.
 ***************************************************************************/
#ifndef WIIBORA_SM_HPP_
#define WIIBORA_SM_HPP_

#include "SettingsMenu.hpp"

class WiiboraSM : public SettingsMenu
{
	public:
		WiiboraSM();
	protected:
		void SetOptionValues();
		int GetMenuInternal();

		OptionList GuiOptions;
};

#endif

/****************************************************************************
 * [RA] New file.
 *
 * RetroAchievements settings: the PC running xeRAbora, and the game list.
 ***************************************************************************/
#ifndef RETROACHIEVEMENTS_SM_HPP_
#define RETROACHIEVEMENTS_SM_HPP_

#include "SettingsMenu.hpp"

class RetroAchievementsSM : public SettingsMenu
{
	public:
		RetroAchievementsSM();
	protected:
		void SetOptionValues();
		int GetMenuInternal();

		OptionList GuiOptions;
};

#endif

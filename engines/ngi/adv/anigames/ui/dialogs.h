/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#ifndef NGI_ANIGAMES_UI_DIALOGS_H
#define NGI_ANIGAMES_UI_DIALOGS_H

#include "ngi/adv/anigames/ui/bars.h"
#include "ngi/adv/anigames/ui/box.h"
#include "ngi/adv/anigames/ui/button.h"
#include "ngi/adv/anigames/ui/dialog.h"

namespace NGI {

namespace AniGames {

class MapObject;

// The letter at the start of the game (GreetDialog_ctor 4230D0, singleton 482D10)
class GreetDialog : public Dialog {
public:
	GreetDialog();
	~GreetDialog() override;

	// GreetDialog_onShow (4231B0)
	void createButtons() override;
	// GreetDialog_onClose (423380): the system menu follows
	void onClose() override;

	// the code at 412B40: the dialog is made new and shown (Screen_show 42BFA0)
	static void show();

private:
	static GreetDialog *_instance;

	TextBox *_text = nullptr;
};

// The pause (PauseDialog_ctor 424400, singleton 482E5C)
class PauseDialog : public Dialog {
public:
	PauseDialog();
	~PauseDialog() override;

	// PauseDialog_onShow (4244E0)
	void createButtons() override;
	// PauseDialog_release (424680)
	void onClose() override;

	// PauseScreen_get (41D410)
	static void show();

private:
	static PauseDialog *_instance;

	TextBox *_text = nullptr;
};

// The options of the game (OptionsDialog_ctor 423D70, singleton 482E68)
class OptionsDialog : public Dialog {
public:
	OptionsDialog();
	~OptionsDialog() override;

	// OptionsDialog_onShow (423EC0)
	void createButtons() override;
	// OptionsDialog_onClose (424230): the options are written to the ini file
	void onClose() override;
	// OptionsDialog_onCommand (424320)
	void onCommand(Control *child, int code) override;

	// OptionsScreen_get (41E140)
	static void show();

private:
	static OptionsDialog *_instance;

	TextBox *_volumeText = nullptr;
	HSlider *_volume = nullptr;
	CheckBox *_safeCursor = nullptr;
	CheckBox *_smoothNav = nullptr;
	CheckBox *_smoothLayers = nullptr;
	CheckBox *_messages = nullptr;
};

// The numbers of an area of the map (TerraDialog_ctor 4246C0, singleton 482E54)
class TerraDialog : public Dialog {
public:
	enum {
		kAnimals = 4,
		kFactors = 5
	};

	TerraDialog();
	~TerraDialog() override;

	// TerraDialog_onShow (424910)
	void createButtons() override;
	// TerraDialog_release (424CC0)
	void onClose() override;

	// ObjectScreen482E54_get (41C1C0)
	static void show();

private:
	// TerraDialog_addAnimalRow (4252A0), TerraDialog_addFactorRow (4254B0)
	void addAnimalRow(int index, int x0, int y0, int x1, int y1, const char *textKey, int picture);
	void addFactorRow(int index, int x0, int y0, int x1, int y1, const char *textKey);
	// TerraDialog_refresh (424CE0)
	void refresh();

	static TerraDialog *_instance;

	TextBox *_areaText = nullptr;
	TextBox *_quantity = nullptr;
	TextBox *_levels = nullptr;
	TextBox *_animalLabels[kAnimals];
	ToggleButton *_animalToggles[kAnimals];
	TextBox *_animalValues[kAnimals];
	TextBox *_factorLabels[kFactors];
	ProgressBar *_factorBars[kFactors];
};

// The people of a village (VillageDialog_ctor 425680, singleton 482E50)
class VillageDialog : public Dialog {
public:
	VillageDialog();
	~VillageDialog() override;

	// VillageDialog_onShow (425890)
	void createButtons() override;
	// VillageDialog_release (425E80)
	void onClose() override;

	// ObjectScreen482E50_get (41C270) and VillageDialog_showFor (425EA0)
	static void show(MapObject *village);

private:
	static VillageDialog *_instance;

	MapObject *_village = nullptr;
	TextBox *_houses = nullptr;
	TextBox *_educationLabel = nullptr;
	TextBox *_employmentLabel = nullptr;
	ProgressBar *_education = nullptr;
	ProgressBar *_employment = nullptr;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif

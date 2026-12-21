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

#include "common/savefile.h"
#include "common/system.h"

#include "ngi/ngi.h"
#include "ngi/adv/anigames/ui/book.h"
#include "ngi/adv/anigames/ui/dialogs.h"
#include "ngi/adv/anigames/ui/goalscreens.h"
#include "ngi/adv/anigames/ui/listmenu.h"
#include "ngi/adv/anigames/ui/mapcontext.h"
#include "ngi/adv/anigames/ui/statscreen.h"
#include "ngi/adv/anigames/ui/ui.h"

namespace NGI {

namespace AniGames {

void MapHost::selectGoal(int goal) {
	ScenarioDialog::select(goal);

	if (ui()->map()->_status)
		ui()->map()->_status->clear();
}

void MapHost::showScreen(int screen) {
	switch (screen) {
	case kGoals:
		GoalsScreen::show();
		break;

	case kFeedback:
		FeedbackScreen::show();
		break;

	case kDeals:
		DealsScreen::show();
		break;

	case kStats:
		StatScreen::show();
		break;

	case kPause:
		PauseDialog::show();
		break;

	case kOptions:
		OptionsDialog::show();
		break;

	default:
		warning("STUB/untested: Screen_show of the screen %d", screen);
		break;
	}
}

// FilterPanel_onCommand (41DE00) case 8: the book is made when there is none
void MapHost::showHelp(const char *name) {
	if (!HelpScreen::instance())
		HelpScreen::get();

	HelpScreen::instance()->open(name);
}

void MapHost::showTerra() {
	TerraDialog::show();
}

void MapHost::showVillage(MapObject *village) {
	VillageDialog::show(village);
}

// ShellExecute of the address (Shell_open)
void MapHost::openUrl(const Common::String &url) {
	g_system->openUrl(url);
}

void MapHost::showSystemMenu() {
	warning("STUB/untested: the system menu");
}

// the file of the save area that stands for a file of the original
bool MapHost::readFile(const Common::String &name, Common::String &text) {
	Common::ScopedPtr<Common::InSaveFile> file(g_system->getSavefileManager()->openForLoading(g_ngi->getSaveStateName(0) + "." + name));

	if (!file)
		return false;

	text.clear();

	while (!file->eos()) {
		char buffer[256];
		const uint32 size = file->read(buffer, sizeof(buffer));

		if (!size)
			break;

		text += Common::String(buffer, size);
	}

	return true;
}

bool MapHost::writeFile(const Common::String &name, const Common::Array<byte> &data) {
	Common::ScopedPtr<Common::OutSaveFile> file(g_system->getSavefileManager()->openForSaving(g_ngi->getSaveStateName(0) + "." + name));

	if (!file)
		return false;

	file->write(data.data(), data.size());
	file->finalize();

	return !file->err();
}

} // End of namespace AniGames

} // End of namespace NGI

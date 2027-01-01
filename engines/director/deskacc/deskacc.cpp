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

#include "common/debug.h"

#include "director/director.h"
#include "director/lingo/lingo.h"
#include "director/deskacc/deskacc.h"

namespace Director {

static const struct DeskAccessory {
	const char *name;
	void (*open)();
	bool isIdle;		// Works when the player is idle, that is after it has shown the next frame
} deskAccessories[] = {
	{ "Eagle",		openEagle,	true },	// MacDraw II, lessons
	{ "Eagle2",		openEagle2,	true },	// MacDraw II, lessons
	{ "Eagle3",		openEagle3,	true },	// MacDraw II
	{ "Eagle4",		openEagle4,	true },	// Scanner Tour
	{ "Gustavo",	openGustavo,	false },	// Mac II Software Overview
	{ "Kerry",		openKerry,	false },	// StarDate
	{ "SleepDA",	nullptr,	false },		// Tours of portables, only keeps them awake
	{ nullptr,		nullptr,	false }
};

void openDeskAccessory(const Common::String &name) {
	debugC(3, kDebugLingoExec, "openDeskAccessory(): '%s'", name.c_str());

	for (const DeskAccessory *da = deskAccessories; da->name; da++) {
		if (name.equalsIgnoreCase(da->name)) {
			if (da->isIdle)
				g_director->_deskAccessory = da->open;
			else if (da->open)
				da->open();

			return;
		}
	}

	warning("openDeskAccessory(): Unhandled desk accessory '%s'", name.c_str());
}

void runDeskAccessory() {
	void (*open)() = g_director->_deskAccessory;
	g_director->_deskAccessory = nullptr;
	if (open)
		open();
}

Datum &savedVarVW(char letter) {
	return g_lingo->_globalvars[Common::String::format("vwSavedNum_%c", letter)];
}

bool waitTicks(int ticks) {
	g_director->draw();
	for (int i = 0; i < ticks; i++) {
		if (g_director->processSysEvents(true) || g_director->shouldQuit())
			return true;

		g_director->delayMillis(1000 / 60);
		g_system->updateScreen();		// The mouse pointer moves
	}

	return false;
}

} // End of namespace Director

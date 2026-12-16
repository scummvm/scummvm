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

#include "common/textconsole.h"

#include "ngi/ngi.h"
#include "ngi/aw/vladimir/framework.h"

// What the HUD calls in the hero: a warned stand-in until the hero is ported

namespace NGI {

namespace Vladimir {

using Lostpilots::CHeroBase;

static void warnOnce(bool &warned, const char *name) {
	if (warned)
		return;

	warned = true;
	warning("STUB/untested: %s is a stand-in", name);
}

// CHeroKnyazVladimir_drawHud (404FF0)
void CHeroKnyazVladimir_drawHud(CHeroBase *hero, void *screen) {
	static bool warned = false;

	warnOnce(warned, "CHeroKnyazVladimir_drawHud");
}

// CHeroKnyazVladimir_getBonusValue (4058B0)
int CHeroKnyazVladimir_getBonusValue(CHeroBase *hero, int idBonus) {
	static bool warned = false;

	warnOnce(warned, "CHeroKnyazVladimir_getBonusValue");

	return 0;
}

// the lives of CHeroKnyazVladimir (+652)
int CHeroKnyazVladimir_getLives(CHeroBase *hero) {
	static bool warned = false;

	warnOnce(warned, "CHeroKnyazVladimir_getLives");

	return 0;
}

// the most lives of CHeroKnyazVladimir (+656)
int CHeroKnyazVladimir_getMaxLives(CHeroBase *hero) {
	static bool warned = false;

	warnOnce(warned, "CHeroKnyazVladimir_getMaxLives");

	return 0;
}

} // End of namespace Vladimir

} // End of namespace NGI

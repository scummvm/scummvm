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

#include "ngi/ngi.h"
#include "ngi/messages.h"
#include "ngi/statics.h"
#include "ngi/adv/barmalei/core.h"
#include "ngi/adv/barmalei/motion.h"
#include "ngi/adv/barmalei/scene.h"
#include "ngi/adv/barmalei2000/tools.h"

namespace NGI {

namespace Barmalei2000 {

// Scene_removeAniById (43C320)
void removeAniById(Barmalei::Core &game, int id) {
	if (!game._scene)
		return;

	AniObject *ani = game._scene->aniById(id, 0);

	if (ani) {
		game._scene->removeAni(ani);
		Barmalei::Ani::reset(ani);
		ani->_initialCounter = 0;
	}
}

// Stage_updateCursorVisibility (43ACB0)
void updateCursorVisibility(Barmalei::Core &game, int stage) {
	game.showCursor(stage != 22 && stage != 24);
}

namespace {

int diceRoll() {
	return g_ngi->_rnd.getRandomNumber(32767);
}

}

// Parrot_randomIdleMessage (42F580)
int pickAmbientMessage(const uint16 *messages, int count, int divisor, int (*roll)()) {
	if (!roll)
		roll = diceRoll;

	// crash guard: the original divides by the divisor and the count without a test
	if (!messages || !count || !divisor || roll() % divisor)
		return -1;

	return messages[roll() % count];
}

void playRandomAmbientMessage(Barmalei::Core &game, const uint16 *messages, int count, int divisor) {
	const int kind = pickAmbientMessage(messages, count, divisor);

	if (kind < 0)
		return;

	Message *message = new Message(0, kind, 0, 0, 0, 1, 0, 0, 0);

	Barmalei::Core::globalHandler(game, message);
	delete message;
}

} // End of namespace Barmalei2000

} // End of namespace NGI

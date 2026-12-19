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

#include "common/system.h"

#include "ngi/ngi.h"
#include "ngi/adv/barmalei2000/demo.h"
#include "ngi/adv/barmalei2000/game.h"
#include "ngi/adv/barmalei2000/menu.h"

namespace NGI {

namespace Barmalei2000 {

namespace {

enum {
	kPollMs = 10
};

}

// PeekMessage of the key messages (0x100 to 0x108) and of the mouse messages (0x200 to 0x209) with
// the removal: what waits is dropped
void dropInput(Game &game) {
	Common::EventManager *manager = g_system->getEventManager();
	Common::Event event;

	settleClock();

	while (manager->pollEvent(event))
		game._events.push_back(event);

	for (Common::List<Common::Event>::iterator it = game._events.begin(); it != game._events.end();) {
		switch (it->type) {
		case Common::EVENT_KEYDOWN:
		case Common::EVENT_KEYUP:
		case Common::EVENT_MOUSEMOVE:
		case Common::EVENT_LBUTTONDOWN:
		case Common::EVENT_LBUTTONUP:
		case Common::EVENT_RBUTTONDOWN:
		case Common::EVENT_RBUTTONUP:
		case Common::EVENT_MBUTTONDOWN:
		case Common::EVENT_MBUTTONUP:
		case Common::EVENT_WHEELUP:
		case Common::EVENT_WHEELDOWN:
			it = game._events.erase(it);
			break;

		default:
			++it;
			break;
		}
	}
}

// the loop of the end screen: a key message or the press of the left button ends it, the request
// to quit counts as a key; the result is what ended it, 'k' or 'd'
char waitForEnd(Game &game) {
	for (;;) {
		bool down;
		int key;

		if (takeKey(game, down, key))
			return 'k';

		int kind;
		int x;
		int y;

		if (takeMouse(game, kind, x, y)) {
			if (kind == 0x201)
				return 'd';

			continue;
		}

		game.present();
		g_system->delayMillis(kPollMs);
	}
}

// App_windowProc (441050, in the demo 440C10) WM_CLOSE: the Polish demo shows its end screen
// first, the default procedure then destroys the window and the game ends
void Game::closeWindow() {
	if (_closing)
		return;

	_closing = true;

	if (g_ngi->isDemo())
		showDemoEnd();

	g_ngi->quitGame();
}

// The end screen of the Polish demo (442D20): the logo plays again, a key or a click ends the game
void Game::showDemoEnd() {
	fadePalette(0, 256, -1, false);
	_status = nullptr;
	renderStatusPanel(true);
	playMovie("logo", true, false);
	dropInput(*this);
	waitForEnd(*this);
}

} // End of namespace Barmalei2000

} // End of namespace NGI

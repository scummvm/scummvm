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
#include "common/system.h"

#include "graphics/managed_surface.h"

#include "ngi/ngi.h"
#include "ngi/debugger/dt-internal.h"
#include "ngi/adv/newrobinson/module.h"
#include "ngi/adv/newrobinson/newrobinson.h"
#include "ngi/adv/newrobinson/minigames/crypt.h"
#include "ngi/adv/newrobinson/minigames/minigame.h"

namespace NGI {
namespace DT {

namespace {

using Newrobinson::Game;
using Newrobinson::MiniGame;

uint32 hashPicture(const Graphics::ManagedSurface &surface) {
	uint32 hash = 0x811C9DC5;

	for (int y = 0; y < surface.h; y++) {
		const byte *row = static_cast<const byte *>(surface.getBasePtr(0, y));

		for (int x = 0; x < surface.w; x++)
			hash = (hash ^ row[x]) * 0x01000193;
	}

	return hash;
}

// The input of a game that nobody plays: messages put in the queue one after the other
class ScriptProbe : public Newrobinson::MiniGameProbe {
public:
	void click(int x, int y, uint32 wait = 80) {
		move(x, y, wait);
		add(Common::EVENT_LBUTTONDOWN, x, y, Common::KEYCODE_INVALID, 20);
	}

	void rightClick(int x, int y, uint32 wait = 80) {
		move(x, y, wait);
		add(Common::EVENT_RBUTTONDOWN, x, y, Common::KEYCODE_INVALID, 20);
	}

	void move(int x, int y, uint32 wait = 40) {
		add(Common::EVENT_MOUSEMOVE, x, y, Common::KEYCODE_INVALID, wait);
	}

	void key(Common::KeyCode code, uint32 wait = 80) {
		add(Common::EVENT_KEYDOWN, 0, 0, code, wait);
	}

	void wait(uint32 ms) {
		add(Common::EVENT_INVALID, 0, 0, Common::KEYCODE_INVALID, ms);
	}

	bool done() const { return _at >= _steps.size(); }

	// a game that is built after its init: the script is made when the first pass comes
	virtual void build(MiniGame &game) {}

	void pass(MiniGame &game, int count) override {
		if (count == 0)
			build(game);

		const uint32 now = g_system->getMillis();

		if (_at >= _steps.size() || now < _due)
			return;

		const Step &step = _steps[_at++];

		if (step._event.type != Common::EVENT_INVALID)
			game._game._events.push_back(step._event);

		_due = now + step._wait;
	}

private:
	struct Step {
		Common::Event _event;
		uint32 _wait = 0;
	};

	Common::Array<Step> _steps;
	uint _at = 0;
	uint32 _due = 0;

	void add(Common::EventType type, int x, int y, Common::KeyCode code, uint32 wait) {
		Step step;

		step._event.type = type;
		step._event.mouse = Common::Point(x, y);
		step._event.kbd.keycode = code;
		step._wait = wait;
		_steps.push_back(step);
	}
};

// the mini game runs with the input of the probe; the picture after it is hashed
bool play(Game &game, MiniGame *mini, ScriptProbe &probe, const char *name) {
	game._miniProbe = &probe;

	const uint32 start = g_system->getMillis();
	const bool won = mini->run();

	game._miniProbe = nullptr;
	debug("DT nrmini %s won=%d state=%d script %s after %u ms hash=%08x", name, won ? 1 : 0, mini->_state, probe.done() ? "done" : "NOT done",
		g_system->getMillis() - start, hashPicture(game._indexed));

	return won;
}

// ---- the cryptogram: every letter is put on its glyph ----

class CryptProbe : public ScriptProbe {
public:
	bool _wrong;

	explicit CryptProbe(bool wrong) : _wrong(wrong) {}

	void build(MiniGame &mini) override {
		Newrobinson::Crypt &crypt = static_cast<Newrobinson::Crypt &>(mini);

		if (_wrong) {
			// a click on the board without a letter, a wrong letter, the reset button, the exit button
			click(300, 200);
			click(crypt._trayLeft + 5, 30);
			click(crypt._trayLeft + 5, 30);
			click(52, 88);
			click(300, 200);
			click(crypt._trayLeft + 26, 30);
			click(52, 88);
			click(10, 410);
			click(600, 420);

			return;
		}

		bool done[32] = {};

		for (int cell = 0; cell < Newrobinson::kCryptCells; cell++) {
			const int code = crypt._solution[cell];

			if (code < 0 || code >= crypt._size)
				continue;

			int letter = -1;

			for (int k = 0; k < crypt._size; k++) {
				if (crypt._perm[k] == code)
					letter = k;
			}

			if (letter < 0 || done[letter])
				continue;

			done[letter] = true;
			click(crypt._trayLeft + 21 * letter + 5, 30);
			click(48 + 21 * (cell / 10) + 5, 84 + 30 * (cell % 10) + 5);
		}
	}
};

void testCrypt(Game &game, int size, bool wrong) {
	Common::ScopedPtr<MiniGame> mini(Newrobinson::createCrypt(game, *game._miniMemory, size));
	CryptProbe probe(wrong);

	play(game, mini.get(), probe, wrong ? "crypt_wrong" : "crypt_solve");
}

} // End of anonymous namespace

// dttest=nrmini: every mini game boots from a new game and plays with scripted mouse input
void selfTestNrMini(const Common::String &what) {
	Game *game = Newrobinson::activeGame();

	if (!game) {
		debug("DT nrmini: the game is not New Robinson");

		return;
	}

	game->loadBegin();

	if (!game->_miniMemory)
		game->_miniMemory.reset(new Newrobinson::MiniGameMemory());

	// nrmini_playN or nrmini_playN_P: the game N with the parameter P and the input of the player
	if (what.hasPrefix("nrmini_play")) {
		const int number = atoi(what.c_str() + 11);
		const int under = what.findLastOf('_');
		int param = 0;

		if (under > 10)
			param = atoi(what.c_str() + under + 1);

		const bool won = game->startMiniGame(number, param);

		debug("DT nrmini play %d won=%d", number, won ? 1 : 0);

		return;
	}

	const bool all = what == "nrmini";
	const int find6 = game->intVarFind("Find6");
	const int letters = find6 >= 0 ? game->_intVars[find6]._value : 30;

	if (all || what == "nrmini_crypt") {
		testCrypt(*game, letters, true);
		testCrypt(*game, letters, false);
	}
}

} // namespace DT
} // namespace NGI

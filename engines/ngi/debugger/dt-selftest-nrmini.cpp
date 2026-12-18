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
#include "ngi/adv/newrobinson/minigames/balloon.h"
#include "ngi/adv/newrobinson/minigames/checkers.h"
#include "ngi/adv/newrobinson/minigames/crypt.h"
#include "ngi/adv/newrobinson/minigames/house.h"
#include "ngi/adv/newrobinson/minigames/map.h"
#include "ngi/adv/newrobinson/minigames/pipe.h"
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

	bool done() const { return _at >= _steps.size() && _finished; }

	// a game that is built after its init: the script is made when the first pass comes
	virtual void build(MiniGame &game) {}
	// more of the script, made from the state of the game; false when the script is complete
	virtual bool refill(MiniGame &game) { return false; }

	void pass(MiniGame &game, int count) override {
		if (count == 0)
			build(game);

		const uint32 now = g_system->getMillis();

		if (now < _due)
			return;

		if (_at >= _steps.size() && !_finished) {
			_steps.clear();
			_at = 0;
			_finished = !refill(game);
			_due = now + 30;
		}

		if (_at >= _steps.size())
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
	bool _finished = false;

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

// ---- the map: the pieces are turned and put at their places, from the piece 10 outwards ----

class MapProbe : public ScriptProbe {
public:
	explicit MapProbe(bool solve) : _solve(solve) {}

	void build(MiniGame &mini) override {
		if (!_solve)
			return;

		bool seen[Newrobinson::kMapPieces] = {};

		_order.push_back(10);
		seen[10] = true;

		for (uint i = 0; i < _order.size(); i++) {
			for (int j = 0; j < Newrobinson::kMapPieces; j++) {
				if (!seen[j] && Newrobinson::Map::kAdjacent[_order[i]][j]) {
					seen[j] = true;
					_order.push_back(j);
				}
			}
		}
	}

	bool refill(MiniGame &mini) override {
		Newrobinson::Map &map = static_cast<Newrobinson::Map &>(mini);

		if (!_solve || map._solved || _next >= _order.size())
			return false;

		const int piece = _order[_next];
		Newrobinson::MapPiece &p = map._pieces[piece];

		if (!map._dragging) {
			Common::Point at;

			if (!visiblePoint(map, piece, at)) {
				// the piece is under the pieces that are put together: they move away
				if (_moves++ > 6) {
					debug("DT nrmini map: the piece %d cannot be picked", piece);
					_next = _order.size();

					return false;
				}

				for (uint k = 0; k < _next; k++) {
					if (visiblePoint(map, _order[k], at)) {
						click(at.x, at.y);
						_mouse = at;
						_relocate = true;

						return true;
					}
				}

				return false;
			}

			click(at.x, at.y);
			_mouse = at;

			return true;
		}

		if (_relocate) {
			// the group is put down 260 pixels to the right or to the left
			_relocate = false;
			_mouse.x += _mouse.x < 320 ? 260 : -260;
			click(_mouse.x, _mouse.y);

			return true;
		}

		if (p._rotation != 0) {
			rightClick(_mouse.x, _mouse.y);

			return true;
		}

		int dx = 0;
		int dy = 0;

		if (piece != 10) {
			for (uint k = 0; k < _next; k++) {
				const int other = _order[k];

				if (!Newrobinson::Map::kAdjacent[piece][other])
					continue;

				const Newrobinson::MapPiece &o = map._pieces[other];
				const int wantX = Newrobinson::Map::kTarget[piece][0] - Newrobinson::Map::kTarget[other][0];
				const int wantY = Newrobinson::Map::kTarget[piece][1] - Newrobinson::Map::kTarget[other][1];
				const int haveX = p._x + o._width[0] / 2 - p._width[0] / 2 - o._x;
				const int haveY = p._y + o._height[0] / 2 - p._height[0] / 2 - o._y;

				dx = wantX - haveX;
				dy = wantY - haveY;

				break;
			}
		}

		_mouse = Common::Point(_mouse.x + dx, _mouse.y + dy);
		click(_mouse.x, _mouse.y);
		_next++;

		return true;
	}

private:
	bool _solve;
	Common::Array<int> _order;
	uint _next = 0;
	Common::Point _mouse;
	bool _relocate = false;
	int _moves = 0;

	// a point where the piece is the top one
	static bool visiblePoint(const Newrobinson::Map &map, int piece, Common::Point &at) {
		const Newrobinson::MapPiece &p = map._pieces[piece];
		const NGI::Ngb &ngb = *p._ngb[p._rotation];

		for (int y = ngb._y0; y <= ngb._y1; y += 2) {
			for (int x = ngb._x0; x <= ngb._x1; x += 2) {
				if (map.pieceAt(Common::Point(x, y)) == piece) {
					at = Common::Point(x, y);

					return true;
				}
			}
		}

		return false;
	}
};

void testMap(Game &game, int parts, bool solve) {
	Common::ScopedPtr<MiniGame> mini(Newrobinson::createMap(game, *game._miniMemory, parts));
	MapProbe probe(solve);

	if (!solve) {
		// a few more messages that the player can send
		probe.key(Common::KEYCODE_F1, 100);
		probe.rightClick(200, 200);
		probe.click(300, 300);
		probe.rightClick(300, 300);
		probe.move(310, 320);
		probe.click(310, 320);
		probe.key(Common::KEYCODE_ESCAPE, 100);
	}

	play(game, mini.get(), probe, solve ? "map_solve" : "map_play");
}

// ---- the house: the parts are built from the floor up ----

class HouseProbe : public ScriptProbe {
public:
	bool refill(MiniGame &mini) override {
		Newrobinson::House &house = static_cast<Newrobinson::House &>(mini);
		static const int order[Newrobinson::kHousePieces] = { 12, 11, 13, 9, 14, 10, 8, 5, 6, 7, 3, 4, 2, 1, 0, 15, 16 };

		if (_next >= Newrobinson::kHousePieces)
			return false;

		if (!_drawn) {
			// the pictures get their places when they are drawn
			_drawn = true;
			wait(300);

			return true;
		}

		if (house._mode == Newrobinson::House::kModeFalling || house._mode == Newrobinson::House::kModeBuilt) {
			wait(100);

			return true;
		}

		const int piece = order[_next];
		Newrobinson::HousePiece &p = house._pieces[piece];

		if (house._mode == Newrobinson::House::kModeFree) {
			if (p._placed) {
				_next++;
				_tries = 0;
				wait(10);

				return true;
			}

			if (_tries++ > 4) {
				debug("DT nrmini house: the part %d does not stay", piece);
				_next = Newrobinson::kHousePieces;

				return false;
			}

			// the point of the part nearest to its centre, so that the drop is left of the shelf
			int best = -1;
			Common::Point at;

			for (int y = 0; y < 480; y += 2) {
				for (int x = 324; x < 640; x += 2) {
					const int distance = ABS(x - p._x) + ABS(y - p._y);

					if ((best < 0 || distance < best) && house.pieceAt(Common::Point(x, y)) == piece) {
						best = distance;
						at = Common::Point(x, y);
					}
				}
			}

			if (best >= 0) {
				click(at.x, at.y);
				_mouse = at;

				return true;
			}

			debug("DT nrmini house: the part %d cannot be picked", piece);
			_next = Newrobinson::kHousePieces;

			return false;
		}

		if (p._rotation != 0) {
			rightClick(_mouse.x, _mouse.y);

			return true;
		}

		const Common::Point goal = house.target(piece);

		_mouse = Common::Point(_mouse.x + goal.x - p._x, _mouse.y + goal.y - 20 - p._y);
		click(_mouse.x, _mouse.y);

		return true;
	}

private:
	uint _next = 0;
	bool _drawn = false;
	int _tries = 0;
	Common::Point _mouse;
};

void testHouse(Game &game, bool solve) {
	Common::ScopedPtr<MiniGame> mini(Newrobinson::createHouse(game, *game._miniMemory, 0));

	if (solve) {
		HouseProbe probe;

		play(game, mini.get(), probe, "house_solve");
	} else {
		ScriptProbe probe;

		// a click beside the parts, a part turned and dropped, F1, the exit button
		probe.click(100, 100);
		probe.key(Common::KEYCODE_F1, 100);
		probe.rightClick(400, 100);
		probe.click(500, 300);
		probe.rightClick(500, 300);
		probe.click(600, 300);
		probe.click(500, 250);
		probe.click(150, 50);
		probe.wait(500);
		probe.click(600, 440);
		play(game, mini.get(), probe, "house_play");
	}
}

// ---- the organ: the tubes go to their places and the button plays the melody ----

class PipeProbe : public ScriptProbe {
public:
	void build(MiniGame &mini) override {
		Newrobinson::Pipe &pipe = static_cast<Newrobinson::Pipe &>(mini);
		// the tube of every place: the winning row, or the tubes in their own order
		static const int winning[8] = { 2, 0, 1, 3, 4, 5, 6, 7 };

		wait(300);

		for (int place = 0; place < 8; place++) {
			const int tube = _solve ? winning[place] : place;
			const Newrobinson::PipeTube &t = pipe._tubes[tube];

			if (!t._ngb)
				continue;

			click(t._x + t._ngb->width() / 2, t._y + t._ngb->height() / 2);
			click(75 * place + 35, 435);
			wait(400);
		}

		wait(1500);
		// the button of the hero, then the melody plays
		click(230, 250);
		wait(500);

		if (!_solve) {
			// the melody plays for the tubes in their own order and the game goes on, ESC leaves it
			wait(9000);
			key(Common::KEYCODE_ESCAPE, 100);
		}
	}

	explicit PipeProbe(bool solve) : _solve(solve) {}

private:
	bool _solve;
};

void testPipe(Game &game, bool solve) {
	Common::ScopedPtr<MiniGame> mini(Newrobinson::createPipe(game, *game._miniMemory, 7));
	PipeProbe probe(solve);

	play(game, mini.get(), probe, solve ? "pipe_solve" : "pipe_play");
}

// ---- the balloon: the burner keys, the way over the landing place and the landing ----

class BalloonProbe : public ScriptProbe {
public:
	explicit BalloonProbe(bool land) : _land(land) {}

	void build(MiniGame &mini) override {
		if (!_land) {
			// the burner up and down with the keys and the buttons of the bar, then the exit button
			wait(3000);
			key(Common::KEYCODE_UP, 1500);
			key(Common::KEYCODE_UP, 1500);
			click(449, 436, 1500);
			key(Common::KEYCODE_DOWN, 3000);
			click(524, 436, 3000);
			click(599, 436, 100);
		}
	}

	bool refill(MiniGame &mini) override {
		Newrobinson::Balloon &balloon = static_cast<Newrobinson::Balloon &>(mini);

		if (!_land)
			return false;

		// the balloon is put over the landing place and goes down
		if (balloon._phase == Newrobinson::Balloon::kPhaseTakeOff) {
			wait(200);

			return true;
		}

		if (balloon._phase == Newrobinson::Balloon::kPhaseLanding)
			return false;

		balloon._craft._x = balloon._landing._x;
		balloon._craft._y = balloon._landing._y;

		if (balloon._throttle > -2)
			key(Common::KEYCODE_DOWN, 200);
		else
			wait(200);

		return true;
	}

private:
	bool _land;
};

void testBalloon(Game &game, bool land) {
	Common::ScopedPtr<MiniGame> mini(Newrobinson::createBalloon(game, *game._miniMemory, 0));
	BalloonProbe probe(land);

	play(game, mini.get(), probe, land ? "balloon_land" : "balloon_play");
}

// ---- the checkers: the rules on set positions, a move and the two lost games ----

class CheckersProbe : public ScriptProbe {
public:
	enum Mode {
		kRules,
		kWin,
		kLose,
		kChain,
		kMidChain,
		kSideTwo,
		kKing
	};

	explicit CheckersProbe(Mode mode) : _mode(mode) {}

	void build(MiniGame &mini) override {
		Newrobinson::Checkers &c = static_cast<Newrobinson::Checkers &>(mini);

		c._enabled = _mode == kWin || _mode == kLose;

		switch (_mode) {
		case kRules:
			rules(c);
			key(Common::KEYCODE_ESCAPE, 100);
			break;

		case kWin: {
			// the last piece of the computer is taken: the game is set again for the same side
			const char *const rows[6] = { "......", "......", "...b..", "..a...", "......", "......" };

			setBoard(c, rows, 1, true);
			cellClick(2, 3);
			cellClick(4, 1);

			break;
		}

		case kLose: {
			// the computer takes the last piece of the player
			const char *const rows[6] = { "......", "......", "..b...", ".a....", "......", "......" };

			setBoard(c, rows, 1, false);

			break;
		}

		case kChain: {
			// two hops, the man becomes a king on the last one
			const char *const rows[6] = { "b.....", "...b..", "......", "...b..", "..a...", "......" };

			setBoard(c, rows, 1, true);
			cellClick(2, 4);
			cellClick(4, 2);
			cellClick(2, 0);

			break;
		}

		case kMidChain: {
			// the man is on the far row after the first hop and stays a man
			const char *const rows[6] = { "b.....", "..b.b.", ".a....", "......", "......", "......" };

			setBoard(c, rows, 1, true);
			cellClick(1, 2);
			cellClick(3, 0);
			cellClick(5, 2);

			break;
		}

		case kSideTwo: {
			// the player of the side 2 goes down to the last row
			const char *const rows[6] = { "......", "......", "......", "......", ".b....", "....a." };

			setBoard(c, rows, 2, true);
			cellClick(1, 4);
			cellClick(0, 5);

			break;
		}

		case kKing: {
			// a king flies over empty cells
			const char *const rows[6] = { ".....b", "......", "......", "......", "......", "A....." };

			setBoard(c, rows, 1, true);
			cellClick(0, 5);
			cellClick(3, 2);

			break;
		}
		}
	}

	bool refill(MiniGame &mini) override {
		Newrobinson::Checkers &c = static_cast<Newrobinson::Checkers &>(mini);

		if (_mode == kRules)
			return false;

		if (++_polls > 400) {
			debug("DT nrmini checkers %d: no end of the script", static_cast<int>(_mode));
			key(Common::KEYCODE_ESCAPE, 100);

			return false;
		}

		switch (_mode) {
		case kWin:
			if (c._side == 1 && c._turn && !c._animation && !c._length && pieces(c) == 12) {
				// the colours on the screen after the fade against the palette of the game
				int differ = 0;
				int most = 0;

				for (int i = 0; i < 256; i++) {
					for (int k = 0; k < 3; k++) {
						const int delta = ABS(static_cast<int>(c._game._colors[i][k]) - static_cast<int>(c._palette[4 * i + 2 - k]));

						if (delta) {
							differ++;
							most = MAX(most, delta);
						}
					}
				}

				debug("DT nrmini checkers win: the pieces are in their places again, side %d, %d colours differ, by %d at most", c._side, differ, most);
				key(Common::KEYCODE_ESCAPE, 100);

				return false;
			}

			break;

		case kLose:
			if (_stage == 0 && c._side == 2 && c._movie == 10 && !c._animation && !c._length && pieces(c) == 12) {
				debug("DT nrmini checkers lose: the player plays the side 2, the computer moves first");

				const char *const rows[6] = { "......", "......", ".b....", "..a...", "......", "......" };

				setBoard(c, rows, 2, false);
				_stage = 1;
			}

			break;

		case kChain:
		case kMidChain:
			if (!c._turn && !c._animation) {
				const int home = _mode == kChain ? 2 : 17;
				const int expect = _mode == kChain ? 3 : 1;

				debug("DT nrmini checkers %s: cell %d holds %d (expected %d), taken cells %d %d", _mode == kChain ? "chain" : "midchain", home,
					c._board[home], expect, c._board[21], c._board[9]);
				key(Common::KEYCODE_ESCAPE, 100);

				return false;
			}

			break;

		case kSideTwo:
			if (!c._turn && !c._animation) {
				debug("DT nrmini checkers sidetwo: cell 30 holds %d (expected 4)", c._board[30]);
				key(Common::KEYCODE_ESCAPE, 100);

				return false;
			}

			break;

		case kKing:
			if (!c._turn && !c._animation && _stage == 0) {
				debug("DT nrmini checkers king: cell 15 holds %d (expected 3)", c._board[15]);

				const char *const rows[6] = { ".....b", "......", "......", "..b...", "......", "A....." };

				setBoard(c, rows, 1, true);
				cellClick(0, 5);
				cellClick(4, 1);
				_stage = 1;
			} else if (!c._turn && !c._animation && _stage == 1) {
				debug("DT nrmini checkers king: cell 10 holds %d (expected 3), cell 20 holds %d (expected 0)", c._board[10], c._board[20]);
				key(Common::KEYCODE_ESCAPE, 100);

				return false;
			}

			break;

		default:
			break;
		}

		wait(100);

		return true;
	}

private:
	Mode _mode;
	int _stage = 0;
	int _polls = 0;
	int _pass = 0;
	int _fail = 0;

	// the board from six rows: a and b are the men, A and B the kings of the two sides
	static void setBoard(Newrobinson::Checkers &c, const char *const rows[6], int side, bool turn) {
		for (int y = 0; y < 6; y++) {
			for (int x = 0; x < 6; x++) {
				const char ch = rows[y][x];

				c._board[6 * y + x] = ch == 'a' ? 1 : (ch == 'b' ? 2 : (ch == 'A' ? 3 : (ch == 'B' ? 4 : 0)));
			}
		}

		c._side = side;
		c._turn = turn;
		c._length = 0;
		c._captures = 0;
		c._animation = Newrobinson::Checkers::kAnimationNone;
		c._dirty = true;
	}

	static int pieces(const Newrobinson::Checkers &c) {
		int count = 0;

		for (int i = 0; i < 36; i++) {
			if (c._board[i])
				count++;
		}

		return count;
	}

	void cellClick(int x, int y) {
		click(364 + 43 * x + 20, 71 + 43 * y + 20, 150);
	}

	void expect(const char *name, bool value, bool wanted) {
		if (value == wanted) {
			_pass++;
		} else {
			_fail++;
			debug("DT nrmini checkers rules FAIL %s: %d, expected %d", name, value ? 1 : 0, wanted ? 1 : 0);
		}
	}

	static void start(Newrobinson::Checkers &c, int x, int y) {
		c._path[0] = x;
		c._path[1] = y;
		c._length = 1;
	}

	void rules(Newrobinson::Checkers &c) {
		const char *const men[6] = { "......", "...b..", "......", "......", "..a...", "......" };

		setBoard(c, men, 1, true);
		start(c, 2, 4);
		expect("man step left", c.canStep(1, 3), true);
		expect("man step right", c.canStep(3, 3), true);
		expect("man step back", c.canStep(1, 5), false);
		expect("man step straight", c.canStep(2, 3), false);
		expect("man two cells", c.canStep(4, 2), false);
		start(c, 3, 1);
		expect("man of the side 2 down left", c.canStep(2, 2), true);
		expect("man of the side 2 down right", c.canStep(4, 2), true);
		expect("man of the side 2 up", c.canStep(2, 0), false);

		const char *const forced[6] = { "......", "......", "......", "...b..", "..a...", "a....." };

		setBoard(c, forced, 1, true);
		expect("forced: the piece that can take", c.canSelect(2, 4), true);
		expect("forced: the other piece", c.canSelect(0, 5), false);
		expect("forced: must capture", c._mustCapture, true);
		expect("forced: a piece of the other side", c.canSelect(3, 3), false);

		const char *const quiet[6] = { "......", "......", "......", "......", "..a...", "a....." };

		setBoard(c, quiet, 1, true);
		expect("free: the first piece", c.canSelect(2, 4), true);
		expect("free: the second piece", c.canSelect(0, 5), true);
		expect("free: must capture", c._mustCapture, false);

		const char *const back[6] = { "......", "......", "..a...", "...b..", "......", "......" };

		setBoard(c, back, 1, true);
		expect("man takes forward and back: can capture", c.canCapture(2, 2), true);
		start(c, 2, 2);
		expect("man hop down over the other side", c.canJump(4, 4), true);
		expect("man hop over nothing", c.canJump(0, 0), false);

		const char *const own[6] = { "......", "......", "..a...", "...a..", "......", "......" };

		setBoard(c, own, 1, true);
		start(c, 2, 2);
		expect("man hop over an own piece", c.canJump(4, 4), false);
		expect("man cannot capture own", c.canCapture(2, 2), false);

		const char *const king[6] = { "......", "......", "......", "......", "......", "A....." };

		setBoard(c, king, 1, true);
		start(c, 0, 5);
		expect("king flies 3 cells", c.canStep(3, 2), true);
		expect("king flies to the corner", c.canStep(5, 0), true);
		expect("king not along a row", c.canStep(3, 5), false);

		const char *const blocked[6] = { "......", "......", "......", "..a...", "......", "A....." };

		setBoard(c, blocked, 1, true);
		start(c, 0, 5);
		expect("king blocked by an own piece", c.canStep(3, 2), false);
		expect("king blocked, before the piece", c.canStep(1, 4), true);

		const char *const take[6] = { "......", "......", "......", "..b...", "......", "A....." };

		setBoard(c, take, 1, true);
		start(c, 0, 5);
		expect("king can capture", c.canCapture(0, 5), true);
		expect("king hop over one piece, next cell", c.canJump(3, 2), true);
		expect("king hop over one piece, far cell", c.canJump(5, 0), true);
		expect("king hop without a piece", c.canJump(1, 4), false);

		const char *const two[6] = { "......", "......", "......", "..b...", "......", "A....." };

		setBoard(c, two, 1, true);
		c._board[15] = 2;
		start(c, 0, 5);
		expect("king hop over two pieces", c.canJump(4, 1), false);
		expect("king hop over the first piece of two", c.canJump(3, 2), false);

		const char *const mixed[6] = { "......", "......", "...a..", "..b...", "......", "A....." };

		setBoard(c, mixed, 1, true);
		start(c, 0, 5);
		expect("king hop over a piece and an own piece", c.canJump(4, 1), false);

		debug("DT nrmini checkers rules pass=%d fail=%d", _pass, _fail);
	}
};

void testCheckers(Game &game, CheckersProbe::Mode mode, const char *name) {
	Common::ScopedPtr<MiniGame> mini(Newrobinson::createCheckers(game, *game._miniMemory, 0));
	CheckersProbe probe(mode);

	play(game, mini.get(), probe, name);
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

		// a scene is on the screen before the game, the bar and the picture come back after it
		game->sceneGo(game->_scenes[game->_scenes.size() > 3 ? 3 : 0]._name, 0, 0);

		for (int frame = 0; frame < 4; frame++) {
			game->_now += 100;
			game->idleStep();
			game->present();
		}

		const bool won = game->startMiniGame(number, param);

		debug("DT nrmini play %d won=%d", number, won ? 1 : 0);

		// the scene goes on after the game: a few seconds of idle passes for the shots
		const uint32 end = g_system->getMillis() + 8000;

		while (g_system->getMillis() < end && !g_system->getEventManager()->shouldQuit()) {
			game->pumpEvents();
			game->_now += 100;
			game->idleStep();
			game->present();
			g_system->updateScreen();
			g_system->delayMillis(20);
		}

		return;
	}

	const bool all = what == "nrmini";
	const int find6 = game->intVarFind("Find6");
	const int letters = find6 >= 0 ? game->_intVars[find6]._value : 30;

	if (all || what == "nrmini_checkers") {
		testCheckers(*game, CheckersProbe::kRules, "checkers_rules");
		testCheckers(*game, CheckersProbe::kChain, "checkers_chain");
		testCheckers(*game, CheckersProbe::kMidChain, "checkers_midchain");
		testCheckers(*game, CheckersProbe::kSideTwo, "checkers_sidetwo");
		testCheckers(*game, CheckersProbe::kKing, "checkers_king");
		testCheckers(*game, CheckersProbe::kWin, "checkers_win");
		testCheckers(*game, CheckersProbe::kLose, "checkers_lose");
	}

	if (all || what == "nrmini_balloon") {
		testBalloon(*game, false);
		testBalloon(*game, true);
	}

	if (all || what == "nrmini_pipe") {
		testPipe(*game, false);
		testPipe(*game, true);
	}

	if (all || what == "nrmini_house") {
		testHouse(*game, false);
		testHouse(*game, true);
	}

	if (all || what == "nrmini_map") {
		testMap(*game, 12, false);
		testMap(*game, 12, true);
	}

	if (all || what == "nrmini_crypt") {
		testCrypt(*game, letters, true);
		testCrypt(*game, letters, false);
	}
}

} // namespace DT
} // namespace NGI

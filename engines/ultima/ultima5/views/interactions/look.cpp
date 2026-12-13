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

#include "ultima/ultima5/views/interactions/look.h"
#include "common/file.h"
#include "ultima/ultima5/logic/object_items.h"
#include "ultima/ultima5/logic/party_logic.h"
#include "ultima/ultima5/ultima5.h"

namespace Ultima {
namespace Ultima5 {
namespace Views {
namespace Interactions {

// Parts of large things are tiles that point to the next part
constexpr byte TILE_PART_NORTH = 0xE0;
constexpr byte TILE_PART_EAST = 0xE1;
constexpr byte TILE_PART_WEST = 0xE2;
constexpr byte TILE_CLOCK = 0xFA;
constexpr byte TILE_FLAME = 0xDE;
constexpr byte TILE_DUNGEON_ENTRANCE = 0xDF;
constexpr int FLAME_FIRST_MAP = 0x1E;

// Terrain that has to be described in other words
static const char *const SPECIAL_NAME = "*";

// The signs, and the poster in the place it hangs in
constexpr byte TILE_SIGN_FIRST = 0x89;
constexpr byte TILE_SIGN_SECOND = 0x8A;
constexpr byte TILE_SIGN_THIRD = 0xA0;
constexpr byte TILE_SIGN_FOURTH = 0xA4;
constexpr byte TILE_SIGN_POST = 0xF8;
constexpr int POSTER_MAP = 4;
constexpr int POSTER_X = 0x11;
constexpr int POSTER_Y = 0x15;
constexpr int MAP_COUNT = 33;
constexpr int SIGN_NONE = 0xFF;

// Characters in the text of a sign that stand for the same thing every time
constexpr byte SIGN_SPACE_A = 0x26;
constexpr byte SIGN_SPACE_B = 0x27;
constexpr byte SIGN_PART_FIRST = 0x29;
constexpr byte SIGN_PART_LAST = 0x31;
constexpr byte SIGN_PAUSE = 0x0D;
constexpr byte SIGN_BORDER = 0x6C;

// The pieces of the pictures on the signs, that are printed in the rune font
static const char *const SIGN_PARTS[9] = {
	"g              g",
	"jlllllllnllllllk",
	"8lllllllmllllll9",
	"jllllllllllllllk",
	"8llllllllllllll9",
	"hllllk    jlllli",
	"jlllli    hllllk",
	"     g    g     ",
	"     hlllli     "
};

static const char *const SIGN_LAWS =
	"abbbbbbbbbbbbbbc\ng              g\ng  LIVE@BY@[E  g\n"
	"g  EIGHT@LAWS  g\ng              g\ndeeeeeeeeeeeeeef\n";

// Text on the signs is kept to the width of the window, so words aren't wrapped
void Look::put(const Common::String &text) {
	for (uint i = 0; i < text.size(); ++i)
		_log.printChar(text[i]);
}

bool Look::findSign(int level, int x, int y) {
	Common::File f;
	_sign.clear();

	if (!f.open("signs.dat"))
		return false;

	const uint size = f.size();
	byte *data = new byte[size + 1];
	f.read(data, size);
	data[size] = SIGN_NONE;

	const Data::Savegame &sg = _G(savegame);
	uint pos = 0;

	if (sg._mapId < MAP_COUNT)
		pos = READ_LE_UINT16(data + sg._mapId * 2);

	bool found = false;
	while (pos != 0 && pos + 4 < size && data[pos] != SIGN_NONE) {
		if (data[pos + 1] == level && data[pos + 2] == x && data[pos + 3] == y) {
			// A record of only a new line is for the text of the one that follows
			pos += 4;
			while (pos < size && data[pos] == '\n')
				pos += 6;

			for (; pos < size && data[pos] != 0; ++pos)
				_sign.push_back(data[pos]);

			found = true;
			break;
		}

		pos += 4;
		while (pos < size && data[pos++] != 0) {
		}
	}

	delete[] data;
	return found;
}

bool Look::printSign() {
	if (_signPos == 0 && _sign.empty()) {
		_log.setRunes(true);
		put(SIGN_LAWS);
		_log.setRunes(false);
		_log.printChar('\n');
		return true;
	}

	while (_signPos < _sign.size()) {
		const byte c = _sign[_signPos++];

		if (c == SIGN_PAUSE) {
			_log.setRunes(false);
			_waiting = true;
			return false;
		}

		_log.setRunes((c & 0x80) == 0);

		if (c == SIGN_SPACE_A || c == SIGN_SPACE_B) {
			_log.printChar(SIGN_BORDER);
		} else if (c >= SIGN_PART_FIRST && c <= SIGN_PART_LAST) {
			_log.setRunes(true);
			for (const char *p = SIGN_PARTS[c - SIGN_PART_FIRST]; *p; ++p)
				_log.printChar(*p);
		} else {
			_log.printChar(c & 0x7F);
		}
	}

	_log.setRunes(false);
	if (_log.column() != 0)
		_log.printChar('\n');

	_log.printChar('\n');
	return true;
}

void Look::printPoster() {
	const Data::Savegame &sg = _G(savegame);

	_log.setRunes(true);
	put("abbbbbbbbbbbbbc\ng   ");
	_log.setRunes(false);
	put("Wanted:   ");
	_log.setRunes(true);
	put("g\ng");
	_log.setColumn(14);
	put("g\ng");

	for (int i = 0; i < 3; ++i) {
		if (i < sg._partySize) {
			const Common::String name(sg._party[i]._name);

			_log.setRunes(false);
			_log.setColumn(7 - (int)(name.size() / 2));
			put(name);
			_log.setRunes(true);
		}

		_log.setColumn(14);
		put("g\ng");
	}

	_log.setColumn(14);
	put("g\ng");
	_log.setRunes(false);
	put("Dead or Alive");
	_log.setRunes(true);
	put("g\ndeeeeeeeeeeeeeef\n");
	_log.setRunes(false);
	_log.printChar('\n');
}

// Where in the sky the planets are, by the date, for each of them, and which of the dates have them
static const byte SKY_START[8] = { 0x12, 0x02, 0x08, 0x0F, 0x0B, 0x06, 0x04, 0x02 };
static const byte SKY_ROW[8] = { 0x12, 0x11, 0x0F, 0x0D, 0x0B, 0x08, 0x05, 0x01 };
static const byte SKY_STEPS[8 * 22] = {
	0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x01, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00,
	0x00, 0x01, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00,
	0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x01, 0x00,
	0x00, 0x01, 0x00, 0x00, 0x01, 0x00, 0x00, 0x01,
	0x00, 0x00, 0x01, 0x00, 0x00, 0x01, 0x00, 0x00,
	0x01, 0x00, 0x00, 0x01, 0x00, 0x01, 0x00, 0x01,
	0x00, 0x01, 0x00, 0x01, 0x00, 0x01, 0x00, 0x01,
	0x00, 0x01, 0x00, 0x01, 0x00, 0x01, 0x00, 0x01,
	0x01, 0x00, 0x01, 0x00, 0x01, 0x00, 0x01, 0x00,
	0x01, 0x01, 0x00, 0x01, 0x00, 0x01, 0x01, 0x00,
	0x01, 0x00, 0x01, 0x01, 0x00, 0x01, 0x00, 0x01,
	0x01, 0x01, 0x00, 0x01, 0x01, 0x01, 0x00, 0x01,
	0x01, 0x01, 0x01, 0x01, 0x00, 0x01, 0x01, 0x01,
	0x00, 0x01, 0x01, 0x01, 0x00, 0x01, 0x01, 0x01,
	0x01, 0x01, 0x01, 0x00, 0x01, 0x01, 0x01, 0x01,
	0x01, 0x01, 0x01, 0x00, 0x01, 0x01, 0x01, 0x01,
	0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01,
	0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01,
	0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01
};

constexpr byte TILE_WINDOW = 0x59;
constexpr byte TILE_WELL = 0xA1;
constexpr byte TILE_FOUNTAIN = 0xD8;
constexpr int VIEW_LEFT = 8;
constexpr int VIEW_TOP = 8;
constexpr int VIEW_PIXELS = 176;
constexpr int WINDOW_COLUMN = 5;
constexpr int WINDOW_ROW = 10;
constexpr int STAR_COUNT = 80;
constexpr int PLANET_COUNT = 8;
constexpr int PLANET_STEPS = 22;
constexpr int WISH_LENGTH = 12;
constexpr int SUN_FIRST_HOUR = 6;
constexpr int SUN_LAST_HOUR = 17;
constexpr byte COLOR_STAR = 9;
constexpr byte COLOR_MARK = 4;
constexpr int WELL_MAP_A = 0x16;
constexpr int WELL_MAP_B = 0x1F;

void Look::askWell() {
	_log.print("a well.\n\nDrop a coin?");
	_state = STATE_COIN;
}

void Look::wished(const Common::String &wish) {
	static const char *const HORSES[6] = { "corvette", "ferrari", "lamborghini", "lotus", "porsche", "horse" };
	const Data::Savegame &sg = _G(savegame);

	if (wish.empty()) {
		_log.print("Nothing\n");
		return;
	}

	Common::String lower(wish);
	lower.toLowercase();

	bool horse = false;
	for (int i = 0; i < 6; ++i)
		horse |= lower.contains(HORSES[i]);

	if (!horse) {
		_log.print("\nNo effect...\n");
	} else if (sg._mapId != WELL_MAP_A && sg._mapId != WELL_MAP_B) {
		_log.print("\nNo effect...\n");
	} else {
		_log.print("\nPoof!\n");
		g_engine->sound().noise(10, 3000, 2000);
		ObjectItems::summonHorse(sg._mapX + 1, sg._mapY, sg._mapLevel);
	}
}

void Look::lookAtSky() {
	Data::Savegame &sg = _G(savegame);

	if (sg._hour >= SUN_FIRST_HOUR && sg._hour <= SUN_LAST_HOUR) {
		_log.print("the sun!\n");

		int who = sg._activeChar;
		if (who >= sg._partySize)
			who = 0;

		g_engine->sound().noise(10, 0x640, 2000);
		PartyLogic::hurtMember(who, 1);
		return;
	}

	_stars.clear();
	for (int i = 0; i < STAR_COUNT; ++i) {
		const int x = _G(gameRandom).range(9, 0xB6);
		_stars.push_back(Common::Point(x, _G(gameRandom).range(9, 0xAC)));
	}

	_planets.clear();
	for (int i = 0; i < PLANET_COUNT; ++i) {
		int year = sg._year % 100;
		int month = sg._month;
		int day = sg._day;
		int step = SKY_START[i];

		// Back through the days to the one the planets were first at, a step at a time
		while (year > 0x27 || (year == 0x27 && month > 4) || (year == 0x27 && month == 4 && day > 5)) {
			if (--day == 0) {
				day = 0x1C;
				--month;
			}

			if (month == 0) {
				month = 0xD;
				--year;
			}

			do {
				if (--step < 0)
					step = PLANET_STEPS - 1;
			} while (SKY_STEPS[i * PLANET_STEPS + step] == 0);
		}

		Planet planet;
		planet._x = step + 1;
		planet._y = SKY_ROW[i];

		for (int j = 0; j < 3; ++j)
			planet._marked |= sg._unk0322[j] == i + 1;

		_planets.push_back(planet);
	}

	_log.print("the night sky! ");
	_state = STATE_SKY;
}

void Look::draw(View &view) {
	if (_state == STATE_FOUNTAIN) {
		_member.draw(view);
		return;
	}

	if (_state != STATE_SKY)
		return;

	auto s = view.getSurface();
	s.fillRect(Common::Rect(VIEW_LEFT, VIEW_TOP, VIEW_LEFT + VIEW_PIXELS, VIEW_TOP + VIEW_PIXELS), COLOR_BLACK);
	_G(tileset).drawTile(s, VIEW_LEFT + WINDOW_COLUMN * Gfx::TILE_SIZE, VIEW_TOP + WINDOW_ROW * Gfx::TILE_SIZE, TILE_WINDOW);

	for (uint i = 0; i < _stars.size(); ++i)
		s.hLine(_stars[i].x, _stars[i].y, _stars[i].x, COLOR_STAR);

	for (uint i = 0; i < _planets.size(); ++i) {
		const int x = _planets[i]._x * 8;
		const int y = _planets[i]._y * 8;

		s.hLine(x + 6, y + 8, x + 6, COLOR_WHITE);
		for (int j = 0; j < 3; ++j) {
			for (int k = 0; k < 3; ++k) {
				if (x + k <= 0xB0)
					s.hLine(x + k + 7, y + j + 7, x + k + 7, COLOR_WHITE);
			}
		}

		if (x <= 0xAD)
			s.hLine(x + 10, y + 8, x + 10, COLOR_WHITE);

		if (!_planets[i]._marked)
			continue;

		// Marked by the party, the planet is under a red bar
		const int bx = (_planets[i]._x - 1) * 8;
		if (bx > 2) {
			s.vLine(bx + 5, y + 10, y + 12, COLOR_MARK);
			s.vLine(bx + 6, y + 10, y + 12, COLOR_MARK);
			s.vLine(bx + 7, y + 8, y + 12, COLOR_MARK);
		}

		static const byte LIMIT[5] = { 0xAF, 0xAE, 0xAD, 0xAC, 0xAB };
		static const byte TOP[5] = { 8, 6, 6, 5, 5 };
		static const byte BOTTOM[5] = { 12, 10, 10, 8, 7 };

		for (int j = 0; j < 5; ++j) {
			if (bx <= LIMIT[j])
				s.vLine(bx + 8 + j, y + TOP[j], y + BOTTOM[j], COLOR_MARK);
		}
	}
}

bool Look::keypress(const KeypressMessage &msg) {
	if (_state == STATE_COIN) {
		Data::Savegame &sg = _G(savegame);
		const int key = toupper(msg.ascii);

		if (key == 'N') {
			_log.print("No\n");
			return true;
		}

		if (key != 'Y')
			return false;

		_log.print("Yes\n");
		if (sg._gold == 0)
			return true;

		_log.print("\nThy wish?\n");
		--sg._gold;
		_wish.clear();
		_state = STATE_WISH;
		return false;
	}

	if (_state == STATE_WISH) {
		if (!_wish.handleKey(msg, _log, WISH_LENGTH))
			return false;

		_log.print("\n");
		wished(_wish.text());
		return true;
	}

	if (_state == STATE_FOUNTAIN) {
		switch (_member.handleKey(msg)) {
		case PartyMemberChooser::PENDING:
			return false;
		case PartyMemberChooser::CANCELLED:
			_log.print("None!\n");
			return true;
		default:
			break;
		}

		const byte status = _G(savegame)._party[_member.index()]._status;
		_log.print(status == Data::STATUS_DEAD || status == Data::STATUS_SLEEP ? "Incapacitated!\n\n" : "Refreshing...\n");
		return true;
	}

	if (_state == STATE_SKY) {
		_log.print("\n");
		return true;
	}

	if (_waiting) {
		_waiting = false;
		return printSign();
	}

	const DirectionChooser::Result result = _chooser.handleKey(msg, _log);
	if (result == DirectionChooser::PENDING)
		return false;
	if (result == DirectionChooser::CANCELLED)
		return true;

	static const int8 DX[] = { 0, 1, 0, -1 };
	static const int8 DY[] = { -1, 0, 1, 0 };

	const Data::Savegame &sg = _G(savegame);
	byte x = sg._mapX + DX[_chooser.direction()];
	byte y = sg._mapY + DY[_chooser.direction()];
	byte tile = g_engine->getMapTile(x, y);

	_log.print("\nThou dost see\n");

	bool hasActor = false;
	for (int i = 1; i < Data::ACTOR_COUNT && !hasActor; ++i) {
		const Data::ActorRecord actor = sg.getActor(i);
		hasActor = actor._x == x && actor._y == y && actor._z == sg._mapLevel && actor._tile != 0;
	}

	if (!hasActor && (tile == TILE_SIGN_FIRST || tile == TILE_SIGN_SECOND || tile == TILE_SIGN_THIRD ||
			tile == TILE_SIGN_FOURTH || tile == TILE_SIGN_POST)) {
		_log.print("\n");

		if (sg._mapId == POSTER_MAP && sg._mapLevel == 0 && x == POSTER_X && y == POSTER_Y) {
			printPoster();
			return true;
		}

		_signPos = 0;
		if (!findSign(sg._mapLevel, x, y))
			_sign.clear();

		return printSign();
	}

	// An object stands in front of what's beneath it
	for (int i = 1; i < Data::ACTOR_COUNT; ++i) {
		const Data::ActorRecord actor = sg.getActor(i);
		if (actor._x == x && actor._y == y && actor._z == sg._mapLevel && actor._tile != 0) {
			_log.print(_G(lookNames).objectName(actor._tile) + "\n");
			return true;
		}
	}

	while (tile == TILE_PART_NORTH || tile == TILE_PART_EAST || tile == TILE_PART_WEST) {
		if (tile == TILE_PART_NORTH)
			--y;
		else if (tile == TILE_PART_EAST)
			++x;
		else
			--x;

		tile = g_engine->getMapTile(x, y);
	}

	if (tile == TILE_WINDOW) {
		lookAtSky();
		return _state != STATE_SKY;
	}

	if (tile == TILE_WELL) {
		askWell();
		return false;
	}

	if ((tile & 0xFC) == TILE_FOUNTAIN) {
		_log.print("a gurgling fountain!\n\nWho will drink?\n");
		_member.reset();
		_state = STATE_FOUNTAIN;
		return false;
	}

	const Common::String name = _G(lookNames).tileName(tile);
	if (name != SPECIAL_NAME)
		_log.print(name);

	if ((tile & 0xFE) == TILE_CLOCK) {
		int hour = sg._hour % 12;
		if (hour == 0)
			hour = 12;

		_log.print(Common::String::format("%d:%02d%s\n", hour, sg._minute, sg._hour > 11 ? " PM." : " AM."));
	} else if (tile == TILE_FLAME) {
		static const char *const FLAMES[3] = { "Truth\n", "Love\n", "Courage\n" };

		if (sg._mapId >= FLAME_FIRST_MAP && sg._mapId < FLAME_FIRST_MAP + 3)
			_log.print(FLAMES[sg._mapId - FLAME_FIRST_MAP]);
	} else if (tile == TILE_DUNGEON_ENTRANCE) {
		// The dungeons are told apart by where they are
		static const byte DUNGEON_X[8] = { 0xF0, 0x5B, 0x48, 0x7E, 0x9C, 0x3A, 0xEF, 0x80 };
		static const char *const DUNGEON_NAMES[8] = {
			"Deceit\n", "Despise\n", "Destard\n", "Wrong\n", "Covetous\n", "Shame\n", "Hythloth\n", "Doom\n"
		};

		for (int i = 0; i < 8; ++i) {
			if (DUNGEON_X[i] == x)
				_log.print(DUNGEON_NAMES[i]);
		}
	} else if (_log.column() != 0) {
		_log.print("\n");
	}

	return true;
}

} // namespace Interactions
} // namespace Views
} // namespace Ultima5
} // namespace Ultima

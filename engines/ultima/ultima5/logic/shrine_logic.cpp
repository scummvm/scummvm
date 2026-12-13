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

#include "ultima/ultima5/logic/shrine_logic.h"
#include "common/file.h"
#include "ultima/ultima5/data/dungeon_data.h"
#include "ultima/ultima5/data/shrine_data.h"
#include "ultima/ultima5/ultima5.h"

namespace Ultima {
namespace Ultima5 {

constexpr int MESSAGES_START = 0x3AB;
constexpr int MAX_MESSAGE = 2000;
constexpr int KARMA_LIMIT = 99;
constexpr int STAT_LIMIT = 0x1E;
constexpr int GOLD_PER_HUNDRED = 100;
constexpr int REWARD_KARMA = 3;
constexpr int LAST_SHRINE = 7;
constexpr int DEFAULT_SHRINE = 6;
constexpr byte LEFT_BEHIND_MAP = 0x7F;
constexpr byte SEALED_TILE = 0xDF;
constexpr int FIRST_SHADOWLORD_MAP = 0x1E;
constexpr int LAST_SHADOWLORD_MAP = 0x20;
constexpr byte SHADOWLORD_TILE = 0xFC;
constexpr byte SHADOWLORD_SCHEDULE = 6;
constexpr byte RUINS_TILE = 0x1A;
constexpr byte SHRINE_TILE = 0x19;

static Data::Savegame &save() {
	return _G(savegame);
}

Common::String ShrineLogic::message(int offset) {
	Common::String result;
	Common::File f;

	if (!f.open("miscmsg.dat") || !f.seek(MESSAGES_START + offset))
		return result;

	for (int i = 0; i < MAX_MESSAGE && !f.eos(); ++i) {
		const byte ch = f.readByte();
		if (ch == 0)
			break;

		result += (char)ch;
	}

	return result;
}

int ShrineLogic::find(const char *needle, const char *typed) {
	const int needleLength = strlen(needle);
	const int typedLength = strlen(typed);

	if (needleLength > typedLength)
		return -1;

	const int lastStart = typedLength - needleLength;
	int pos = 0;

	do {
		int k;

		for (k = 0; k < needleLength; ++k) {
			int a = needle[k] & 0x7F;
			int b = (byte)typed[pos + k] & 0x7F;

			if (b > 0x60)
				b &= 0x5F;
			if (a > 0x60)
				a &= 0x5F;

			if (a != b)
				break;
		}

		if (k == needleLength)
			return pos;

		pos += k + 1;
	} while (pos <= lastStart);

	return -1;
}

int ShrineLogic::shrineAt(int x, int y) {
	for (int i = 0; i < Data::SHRINE_COUNT; ++i) {
		if (Data::SHRINE_X[i] == x && Data::SHRINE_Y[i] == y)
			return i;
	}

	return DEFAULT_SHRINE;
}

ShrineLogic::Stage ShrineLogic::stage(int shrine) {
	const Data::Savegame &sg = save();
	const int bit = 1 << shrine;

	if ((sg._shrineDone & bit) == 0)
		return STAGE_ORDAIN;

	return (sg._shrineActive & bit) == 0 ? STAGE_OFFER : STAGE_REWARD;
}

void ShrineLogic::ordain(int shrine) {
	save()._shrineActive |= 1 << shrine;
}

bool ShrineLogic::offer(int shrine, int hundreds) {
	Data::Savegame &sg = save();
	(void)shrine;

	if (sg._gold < hundreds * GOLD_PER_HUNDRED)
		return false;

	sg._gold -= hundreds * GOLD_PER_HUNDRED;
	sg._karma = MIN<int>(sg._karma + hundreds, KARMA_LIMIT);
	return true;
}

void ShrineLogic::reward(int shrine, Views::MessageLog &log) {
	Data::Savegame &sg = save();
	Data::Character &leader = sg._party[0];

	sg._shrineActive &= ~(1 << shrine);
	sg._karma = MIN<int>(sg._karma + REWARD_KARMA, KARMA_LIMIT);

	if (Data::SHRINE_STRENGTH[shrine] != 0) {
		leader._str = MIN<int>(leader._str + 1, STAT_LIMIT);
		log.print("Strength +1\n");
	}

	if (Data::SHRINE_DEXTERITY[shrine] != 0) {
		leader._dex = MIN<int>(leader._dex + 1, STAT_LIMIT);
		log.print("Dexterity +1\n");
	}

	if (Data::SHRINE_INTELLIGENCE[shrine] != 0) {
		leader._int = MIN<int>(leader._int + 1, STAT_LIMIT);
		log.print("Intelligence +1\n");
	}

	if (shrine == LAST_SHRINE)
		sg._karma = MIN<int>(sg._karma + REWARD_KARMA, KARMA_LIMIT);
}

ShrineLogic::Spoken ShrineLogic::speak(const char *typed, Views::MessageLog &log, int &shrine, int &x, int &y) {
	static const int8 DX[4] = { -1, 0, 1, 0 };
	static const int8 DY[4] = { 0, 1, 0, -1 };
	Data::Savegame &sg = save();

	for (int word = 0; word < Data::SHRINE_COUNT; ++word) {
		if (find(Data::SHRINE_WORDS[word], typed) == -1)
			continue;

		log.print("\nA word of power is uttered\n");
	g_engine->shake();

		for (int side = 0; side < 4; ++side) {
			const int tx = sg._mapX + DX[side];
			const int ty = sg._mapY + DY[side];
			const byte tile = _G(world).getTile(tx, ty);

			if (tile != Data::SHRINE_GATE_TILES[word] && tile != SEALED_TILE && tile != RUINS_TILE)
				continue;

			if (tile == RUINS_TILE) {
				shrine = word;
				x = tx;
				y = ty;
				return SPOKEN_RUINS;
			}

			if (tx == Data::DUNGEON_ENTRANCE_X[Data::SHRINE_COUNT * 4 + word] &&
					ty == Data::DUNGEON_ENTRANCE_Y[Data::SHRINE_COUNT * 4 + word]) {
				sg._dungeonSealed[word] ^= 0x80;
				_G(world).setTile(tx, ty, tile ^ Data::SHRINE_GATE_TILES[word] ^ SEALED_TILE);
				_G(visibility).invalidate();
			}

			return SPOKEN_EFFECT;
		}

		break;
	}

	log.print("\nNo effect!\n");
	return SPOKEN_NOTHING;
}

bool ShrineLogic::callShadowlord(const char *typed, Views::MessageLog &log) {
	static const char *const NAMES[3] = { "FAULINEI", "ASTAROTH", "NOSFENTOR" };
	Data::Savegame &sg = save();
	int which;

	if (sg._mapId < FIRST_SHADOWLORD_MAP || sg._mapId > LAST_SHADOWLORD_MAP) {
		log.print("\nNo effect!\n");
		return false;
	}

	for (which = 0; which < 3; ++which) {
		if (find(NAMES[which], typed) > -1)
			break;
	}

	if (which == 3 || sg._mapY < 2 || sg._shadowlordPlaces[which] == 0xFF) {
		log.print("\nNo effect!\n");
		return false;
	}

	for (int i = 0; i < Data::ACTOR_COUNT; ++i) {
		if (sg.getActor(i)._tile == SHADOWLORD_TILE) {
			log.print("\nNo effect!\n");
			return false;
		}
	}

	sg._shadowlordSummoned = which;

	// The shadowlord takes a free object, and one of the people of the place
	int slot = -1;
	for (int i = 1; i < Data::ACTOR_COUNT && slot < 0; ++i) {
		if (sg.getActor(i)._tile == 0)
			slot = i;
	}

	int npc = -1;
	for (int i = Data::NPC_COUNT - 1; i >= 0 && npc < 0; --i) {
		if (sg._npcTypes[i] == 0)
			npc = i;
	}

	if (slot < 0 || npc < 0) {
		log.print("\nNo effect!\n");
		return false;
	}

	Data::ActorRecord actor = sg.getActor(slot);
	actor._tile = actor._animTile = SHADOWLORD_TILE;
	actor._x = sg._mapX;
	actor._y = sg._mapY - 2;
	actor._z = sg._mapLevel;
	actor._hull = 0;
	sg.setActor(slot, actor);

	Data::NpcState state = sg.getNpcState(npc);
	state._present = 1;
	state._object = slot;
	state._x = actor._x;
	state._y = actor._y;
	state._z = actor._z;
	sg.setNpcState(npc, state);

	Data::NpcSchedule schedule = sg.getSchedule(npc);
	for (int i = 0; i < Data::NPC_TIME_SLOTS; ++i)
		schedule._time[i] = 0;

	for (int i = 0; i < Data::NPC_SCHEDULE_SLOTS; ++i) {
		schedule._type[i] = SHADOWLORD_SCHEDULE;
		schedule._x[i] = actor._x;
		schedule._y[i] = actor._y;
		schedule._z[i] = actor._z;
	}

	sg.setSchedule(npc, schedule);
	sg._npcTypes[npc] = SHADOWLORD_TILE;

	log.print("\nA shadowlord appears\n");
	g_engine->sound().pulse(0x28A0, 1, 30000, 2000, 2);
	return true;
}

void ShrineLogic::restore(int shrine, int x, int y) {
	save()._shrineRuined[shrine] &= 0x7F;
	_G(world).setTile(x, y, SHRINE_TILE);
	_G(visibility).invalidate();
}

int ShrineLogic::urnCount() {
	const Data::Savegame &sg = save();
	int count = 0;

	for (int i = 1; i < Data::PARTY_MAX; ++i) {
		if (sg._party[i]._mapId == LEFT_BEHIND_MAP)
			++count;
	}

	return count;
}

Common::String ShrineLogic::urnNames() {
	const Data::Savegame &sg = save();
	Common::String result;

	for (int i = 1; i < Data::PARTY_MAX; ++i) {
		if (sg._party[i]._mapId != LEFT_BEHIND_MAP)
			continue;

		Common::String name(sg._party[i]._name);
		name.toUppercase();
		result += name + "\n";
	}

	return result;
}

int ShrineLogic::codexVirtue() {
	const Data::Savegame &sg = save();

	for (int i = 0; i < Data::SHRINE_COUNT; ++i) {
		if ((sg._shrineActive & (1 << i)) != 0)
			return i;
	}

	return -1;
}

} // namespace Ultima5
} // namespace Ultima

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
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 *
 */

#ifndef CBLOOD_GAME_STATE_H
#define CBLOOD_GAME_STATE_H

#include "cblood/hand_motion.h"
#include "cblood/native_save.h"
#include "cblood/startup.h"
#include "common/array.h"
#include "common/random.h"

namespace Common {
class Serializer;
}

namespace CBlood {

struct GameState {
	GameState();

	bool initCoordinates();
	bool destroyPlanet();
	bool disintegrateAlien();
	bool resolvePlanet();
	void setProtectionFailure(bool enabled);

	void synchronize(Common::Serializer &s);

	bool prepareNativeSave(byte *workspace, const byte *selected, const byte *clock, uint16 elapsed);
	bool restoreNativeClock(uint32 playTime);
	NativeSave::LoadResult restoreNativeSave(
			const byte *workspace, uint32 readCount, bool readFailed, byte *selected);

	byte nativeSaveState[NativeSave::kRuntimeSize] = {};
	bool protectionFailure;
	uint16 forceHandTremor;
	HandMotion handMotion;

	Common::Array<byte> dialogue;
	Startup::Language language;
	Common::RandomSource planetRandom;

	byte alienPlanets[Alien::kTableSize];
	byte destroyedCoords[256];
	byte visitedPlanets[256] = {};

	uint16 mapPlanet = 0, alienRewrite = 0xffff;
	uint16 destroyedCount, destroyWriteOffset;
	uint16 oorxxVisitScan, oorxxVisitOffset;
	uint16 carriedAlienOffset, upcomRace;
	uint16 currentPlanet, alienOffset, alienState;
	uint16 bloodDeadline, disintegrationCredit;

	uint32 localSeed, gameStartMillis;

	Dialogue::Flags scriptFlags() { return Dialogue::Flags::fromResource(dialogue); }
	AlienTable aliens() { return AlienTable(alienPlanets); }

private:
	int findResident();
	bool hasDestroyedCoord(uint16 marked) const;
	void relocateAlien(uint16 location);
	void lookupVisit(uint16 key);
};

} // namespace CBlood

#endif

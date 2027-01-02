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

#include "cblood/game_state.h"
#include "cblood/native_clock.h"
#include "cblood/planet.h"
#include "cblood/upcom_data.h"
#include "common/serializer.h"
#include "common/str.h"

namespace CBlood {

GameState::GameState()
	: protectionFailure(false),
	  forceHandTremor(0),
	  language(Startup::kNoLanguage),
	  planetRandom("cblood-planets"),
	  destroyedCount(0),
	  destroyWriteOffset(0),
	  oorxxVisitScan(0xffff),
	  oorxxVisitOffset(0),
	  carriedAlienOffset(0xffff),
	  upcomRace(0),
	  currentPlanet(0),
	  alienOffset(0),
	  alienState(0),
	  bloodDeadline(12000),
	  disintegrationCredit(0),
	  localSeed(0),
	  gameStartMillis(0) {
	memset(destroyedCoords, 0, sizeof(destroyedCoords));
	memset(alienPlanets, 0, sizeof(alienPlanets));
}

void GameState::setProtectionFailure(bool enabled) {
	protectionFailure = enabled;
	forceHandTremor = enabled ? 1 : 0;
	bloodDeadline = enabled ? 0 : 12000;
}

bool GameState::restoreNativeClock(uint32 playTime) {
	uint32 elapsedMillis;

	if (!NativeClock::decodeTime(NativeSave::Runtime(nativeSaveState).savedTime(), elapsedMillis))
		return false;

	gameStartMillis = playTime - elapsedMillis;
	return true;
}

bool GameState::prepareNativeSave(byte *workspace, const byte *selected, const byte *clock, uint16 elapsed) {
	Dialogue::Flags flags = scriptFlags();
	if (!flags.hasBytes(NativeSave::kPackedSize))
		return false;

	NativeSave::syncRuntime(*this, NativeSave::kStore);
	WRITE_BE_UINT16(nativeSaveState + NativeSave::kElapsed, elapsed);
	NativeSave::prepare(workspace, selected, flags.data(), nativeSaveState, clock);

	return true;
}

NativeSave::LoadResult GameState::restoreNativeSave(
		const byte *workspace, uint32 readCount, bool readFailed, byte *selected) {
	Dialogue::Flags flags = scriptFlags();
	if (!flags.hasBytes(NativeSave::kPackedSize))
		return NativeSave::kInvalidRead;

	const NativeSave::LoadResult result =
			NativeSave::restore(workspace, readCount, readFailed, selected, flags.data(), nativeSaveState);
	if (result != NativeSave::kLoaded)
		return result;

	NativeSave::syncRuntime(*this, NativeSave::kRestore);

	return result;
}

bool GameState::disintegrateAlien() {
	bloodDeadline = (uint16)(bloodDeadline + disintegrationCredit);

	if ((int16)carriedAlienOffset < 0)
		return false;

	Dialogue::Flags flags = scriptFlags();
	if (!flags.assign(Alien::flagBit(carriedAlienOffset, Alien::kAlive), false))
		error("CBlood: invalid disintegration target");

	carriedAlienOffset = Alien::kNone;
	return true;
}

bool GameState::initCoordinates() {
	return Planet::initCoordinates(alienPlanets, alienOffset, [this]() {
		return planetRandom.getRandomNumber(0xffffff);
	});
}

int GameState::findResident() {
	const AlienTable table = aliens();
	for (int offset = Alien::kLastOffset; offset >= 0; offset -= Alien::kRecordSize) {
		if (table.location(offset).coordinates() == currentPlanet)
			return offset;
	}

	return -1;
}

bool GameState::hasDestroyedCoord(uint16 marked) const {
	for (uint offset = 0; offset < sizeof(alienPlanets); offset += sizeof(uint16)) {
		if (READ_BE_UINT16(alienPlanets + offset) == marked)
			return true;
	}

	for (uint offset = 0; offset < sizeof(destroyedCoords); offset += sizeof(uint16)) {
		if (READ_BE_UINT16(destroyedCoords + offset) == marked)
			return true;
	}

	return false;
}

void GameState::relocateAlien(uint16 location) {
	if (!Alien::validOffset(alienRewrite))
		error("CBlood: invalid alien rewrite offset");

	aliens().setHome(alienRewrite, location);
	alienOffset = alienRewrite;
}

void GameState::lookupVisit(uint16 key) {
	const uint visitCount = sizeof(visitedPlanets) / sizeof(uint16);
	for (uint i = 0; i < visitCount; ++i) {
		if (READ_BE_UINT16(visitedPlanets + i * sizeof(uint16)) == key) {
			oorxxVisitScan = visitCount - 1 - i;
			return;
		}
	}
}

bool GameState::resolvePlanet() {
	alienOffset = Alien::kNone;
	alienState = 0;
	oorxxVisitScan = 0xffff;

	uint16 visitKey = currentPlanet;
	const int resident = findResident();
	if (resident >= 0) {
		if (aliens().location(resident).destroyed())
			return true;

		alienOffset = resident;
	} else {
		visitKey |= Alien::kDestroyed;
		if (hasDestroyedCoord(visitKey))
			return true;

		if ((int16)alienRewrite >= 0) {
			visitKey &= Alien::kCoordinate;
			relocateAlien(visitKey);
		}
	}

	if (alienOffset != Alien::kNone) {
		const Dialogue::Flags flags = scriptFlags();
		if (!flags.hasBytes(Dialogue::kAlienStateBytes) || !flags.readAlien(alienOffset, alienState))
			error("CBlood: missing alien state");
	}

	lookupVisit(visitKey);
	return false;
}

bool GameState::destroyPlanet() {
	Dialogue::Flags flags = scriptFlags();
	if (!flags.hasBytes(Dialogue::kAlienStateBytes))
		return false;

	if ((int16)alienOffset >= 0 && !Alien::validOffset(alienOffset))
		return false;

	if ((int16)alienOffset < 0 && destroyWriteOffset > sizeof(destroyedCoords) - sizeof(uint16))
		return false;

	const uint kDestructionLimits = 10;
	++destroyedCount;
	if (destroyedCount <= kDestructionLimits)
		flags.assign(Dialogue::kNoPlanetsLost + destroyedCount - 1, false);

	if ((int16)alienOffset < 0) {
		WRITE_BE_UINT16(destroyedCoords + destroyWriteOffset, currentPlanet | Alien::kDestroyed);

		// Native code writes the byte-wrapped next offset into the cache, not its cursor.
		uint16 next = (destroyWriteOffset & 0xff00) | (byte)(destroyWriteOffset + 2);
		WRITE_BE_UINT16(destroyedCoords + 128, next);
	} else {
		aliens().markDestroyed(alienOffset);
		flags.readAlien(alienOffset, alienState);
		flags.assign(Alien::flagBit(alienOffset, Alien::kAlive), false);
		flags.assign(Alien::flagBit(alienOffset, Alien::kNotLostWithPlanet), false);
		flags.assign(Alien::flagBit(alienOffset, Alien::kDynamicTerrain), false);
		alienOffset = Alien::kNone;
	}

	return true;
}

void GameState::synchronize(Common::Serializer &s) {
	s.syncAsByte(language);
	s.syncAsUint16BE(mapPlanet);
	s.syncAsUint32BE(localSeed);

	uint32 seed = planetRandom.getSeed();
	s.syncAsUint32BE(seed);

	if (s.isLoading())
		planetRandom.setSeed(seed);

	s.syncBytes(dialogue.data(), dialogue.size());
}

} // namespace CBlood

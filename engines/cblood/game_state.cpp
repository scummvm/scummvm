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
#include "common/str.h"
namespace CBlood {
GameState::GameState() : protectionFailure(false), forceHandTremor(0),
	language(Startup::kNoLanguage), planetRandom("cblood-planets"),
	destroyedCount(0), destroyWriteOffset(0), oorxxVisitScan(0xffff), oorxxVisitOffset(0),
	carriedAlienOffset(0xffff), upcomRace(0),
	currentPlanet(0), alienOffset(0), alienState(0), bloodDeadline(12000), disintegrationCredit(0),
	localSeed(0), gameStartMillis(0) {
	memset(destroyedCoords, 0, sizeof(destroyedCoords));
	memset(alienPlanets, 0, sizeof(alienPlanets));
}
uint16 GameState::gameClock(uint32 playTime) const {
	return Planet::clockValue(playTime - gameStartMillis);
}
void GameState::setProtectionFailure(bool enabled) {
	protectionFailure = enabled;
	forceHandTremor = enabled ? 1 : 0;
	bloodDeadline = enabled ? 0 : 12000;
}
bool GameState::restoreNativeClock(uint32 playTime) {
	uint32 elapsedMillis;
	if (!NativeClock::decodeTime(nativeSaveState + NativeSave::kClockOffset + 3, elapsedMillis))
		return false;
	gameStartMillis = playTime - elapsedMillis;
	return true;
}

bool GameState::prepareNativeSave(byte *workspace, const byte *selected, const byte *clock, uint16 elapsed) {
	if (dialogue.size() < 0x1830) return false;
	WRITE_BE_UINT16(nativeSaveState, disintegrationCredit);
	WRITE_BE_UINT16(nativeSaveState + 0x08, elapsed);
	WRITE_BE_UINT16(nativeSaveState + 0x0a, bloodDeadline);
	WRITE_BE_UINT16(nativeSaveState + 0x0c, forceHandTremor);
	WRITE_BE_UINT16(nativeSaveState + 0x9a, destroyedCount);
	WRITE_BE_UINT16(nativeSaveState + 0x9c, currentPlanet);
	WRITE_BE_UINT16(nativeSaveState + 0x9e, alienOffset);
	WRITE_BE_UINT16(nativeSaveState + 0xa0, alienState);
	WRITE_BE_UINT16(nativeSaveState + 0xa2, carriedAlienOffset);
	memcpy(nativeSaveState + 0xa4, alienPlanets, sizeof(alienPlanets));
	memcpy(nativeSaveState + 0x1a4, destroyedCoords, sizeof(destroyedCoords));
	WRITE_BE_UINT16(nativeSaveState + 0x2a4, destroyWriteOffset);
	WRITE_BE_UINT16(nativeSaveState + 0x2a6, oorxxVisitScan);
	WRITE_BE_UINT16(nativeSaveState + 0x2a8, oorxxVisitOffset);
	memcpy(nativeSaveState + 0x2aa, visitedPlanets, sizeof(visitedPlanets));
	WRITE_BE_UINT16(nativeSaveState + 0x3aa, alienRewrite);
	NativeSave::prepare(workspace, selected, &dialogue[0x1730], nativeSaveState, clock);
	return true;
}

NativeSave::LoadResult GameState::restoreNativeSave(const byte *workspace, uint32 readCount,
		bool readFailed, byte *selected, byte *icons, uint iconSize) {
	if (dialogue.size() < 0x1830 || (icons && iconSize < 0x101 + 110 * 38 + 1))
		return NativeSave::kInvalidRead;
	NativeSave::LoadResult result = NativeSave::restore(workspace, readCount, readFailed,
		selected, &dialogue[0x1730], nativeSaveState);
	if (result != NativeSave::kLoaded) return result;
	disintegrationCredit = READ_BE_UINT16(nativeSaveState);
	bloodDeadline = READ_BE_UINT16(nativeSaveState + 0x0a);
	forceHandTremor = READ_BE_UINT16(nativeSaveState + 0x0c);
	destroyedCount = READ_BE_UINT16(nativeSaveState + 0x9a);
	currentPlanet = READ_BE_UINT16(nativeSaveState + 0x9c);
	alienOffset = READ_BE_UINT16(nativeSaveState + 0x9e);
	alienState = READ_BE_UINT16(nativeSaveState + 0xa0);
	carriedAlienOffset = READ_BE_UINT16(nativeSaveState + 0xa2);
	memcpy(alienPlanets, nativeSaveState + 0xa4, sizeof(alienPlanets));
	memcpy(destroyedCoords, nativeSaveState + 0x1a4, sizeof(destroyedCoords));
	destroyWriteOffset = READ_BE_UINT16(nativeSaveState + 0x2a4);
	oorxxVisitScan = READ_BE_UINT16(nativeSaveState + 0x2a6);
	oorxxVisitOffset = READ_BE_UINT16(nativeSaveState + 0x2a8);
	memcpy(visitedPlanets, nativeSaveState + 0x2aa, sizeof(visitedPlanets));
	alienRewrite = READ_BE_UINT16(nativeSaveState + 0x3aa);
	if (icons)
		for (uint i = 0; i < 111; ++i) icons[0x101 + i * 38] = nativeSaveState[0x1a + i];
	return result;
}

bool GameState::disintegrateAlien() {
	bloodDeadline = uint16(bloodDeadline + disintegrationCredit);
	if (int16(carriedAlienOffset) < 0) return false;
	const uint bit = 100 + (carriedAlienOffset >> 2) * 5;
	const uint index = 0x1730 + bit / 8;
	if (index >= dialogue.size()) error("CBlood: invalid disintegration target");
	carriedAlienOffset = 0xffff;
	dialogue[index] &= ~byte(1u << (bit & 7));
	return true;
}

bool GameState::initCoordinates() {
	return Planet::initCoordinates(alienPlanets, alienOffset,
		[this]() { return planetRandom.getRandomNumber(0xffffff); });
}

bool GameState::resolvePlanet() {
	alienOffset = oorxxVisitScan = 0xffff;
	alienState = 0;
	uint16 search = currentPlanet;
	for (int offset = 252; offset >= 0; offset -= 4) {
		uint16 coordinate = READ_BE_UINT16(alienPlanets + offset);
		if ((coordinate & 0x7fff) != currentPlanet) continue;
		if (coordinate & 0x8000) return true;
		alienOffset = offset;
		break;
	}
	if (int16(alienOffset) < 0) {
		search |= 0x8000;
		for (uint offset = 0; offset < 512; offset += 2) {
			const byte *word = offset < 256 ? alienPlanets + offset : destroyedCoords + offset - 256;
			if (READ_BE_UINT16(word) == search) return true;
		}
		if (int16(alienRewrite) >= 0) {
			if (alienRewrite > 252 || (alienRewrite & 3)) error("CBlood: invalid alien rewrite offset");
			search &= 0x7fff;
			WRITE_BE_UINT16(alienPlanets + alienRewrite, search);
			WRITE_BE_UINT16(alienPlanets + alienRewrite + 2, search);
			alienOffset = alienRewrite;
		}
	}
	if (int16(alienOffset) >= 0) {
		if (dialogue.size() < 0x1770) error("CBlood: missing alien state");
		const byte *bits = &dialogue[0x1730];
		uint first = 100 + (alienOffset / 4) * 5;
		for (uint bit = 0; bit < 5; ++bit)
			alienState |= ((bits[(first + bit) / 8] >> ((first + bit) & 7)) & 1) << bit;
	}
	for (uint i = 0; i < 128; ++i) {
		if (READ_BE_UINT16(visitedPlanets + i * 2) == search) {
			oorxxVisitScan = 127 - i;
			break;
		}
	}
	return false;
}

bool GameState::destroyPlanet() {
	if (dialogue.size() < 0x1770) return false;
	if (int16(alienOffset) >= 0 && (alienOffset > 252 || (alienOffset & 3))) return false;
	if (int16(alienOffset) < 0 && destroyWriteOffset > 254) return false;
	byte *bits = &dialogue[0x1730];
	auto clearBit = [bits](uint bit) { bits[bit / 8] &= ~(1 << (bit & 7)); };
	++destroyedCount;
	if (destroyedCount <= 10) clearBit(39 + destroyedCount);
	if (int16(alienOffset) < 0) {
		WRITE_BE_UINT16(destroyedCoords + destroyWriteOffset, currentPlanet | 0x8000);
		// Native code writes the byte-wrapped next offset into the cache, not its cursor.
		uint16 next = (destroyWriteOffset & 0xff00) | byte(destroyWriteOffset + 2);
		WRITE_BE_UINT16(destroyedCoords + 128, next);
	} else {
		alienPlanets[alienOffset] |= 0x80;
		uint firstBit = 100 + (alienOffset / 4) * 5;
		alienState = 0;
		for (uint field = 0; field < 5; ++field) {
			uint bit = firstBit + field;
			alienState |= ((bits[bit / 8] >> (bit & 7)) & 1) << field;
		}
		clearBit(firstBit);
		clearBit(firstBit + 1);
		clearBit(firstBit + 4);
		alienOffset = 0xffff;
	}
	return true;
}

} // namespace CBlood

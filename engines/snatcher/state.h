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

#ifndef SNATCHER_STATE_H
#define SNATCHER_STATE_H

#include "common/str.h"
#include "common/rect.h"
#include "common/scummsys.h"

#include "snatcher/mem_mapping.h"

namespace Snatcher {

class SnatcherEngine;
class SceneModule;
class FIO;

struct Config {
	Config() {}
	int16 volumeMusic = 0;
	int16 volumeSFX = 0;
	int16 volumeSpeech = 0;
	int16 lightGunAvailable = 1;
	int16 useLightGun = 0;
	int16 controllerSetup = 0;
	int16 disableStereo = 0;
	int16 mouseControl = 0;
	int16 hasRAMCart = 1;
	int16 hasFreeBuram = 1;
	Common::Point lightGunBias = Common::Point(0, -16);
};

struct SaveInfo {
	SaveInfo() {} 
	struct Slot {
		Slot() {}
		Common::String desc;
		uint16 numSaves = 0;
		uint16 playTime = 0;
		uint8 act = 0;
	} slots[4];
	int16 slotUsage = 0;
	int16 saveCount = 0;
	uint8 act = 0;
};

struct Script {
	Script(uint32 textResourceOffset, int16 &chaptr) : textResOffset(textResourceOffset), phase(chaptr) {}
	~Script() {
		delete[] data;
	}
	const uint8 *getTextResource() const {
		return data + textResOffset;
	}
	uint8 sentenceDone = 0;
	uint8 sentencePos = 0;
	uint8 curFileNo = 0;
	int16 curGfxScript = -1;
	const uint8 *data = nullptr;
	uint32 dataSize = 0;
	uint16 curPos = 0;
	uint16 newPos = 0xFFFF;
	int16 &phase;
	const uint32 textResOffset = 0;

	struct Temp {
		uint8 curFileNo = 0;
		uint16 curPos = 0;
		uint16 arr4[4] = {0};
	} temp;
};

struct InputState {
	uint16 singleFrameControllerFlags = 0;
	uint16 sustainedControllerFlags = 0;
	uint16 singleFrameControllerFlagsRemapped = 0;
	uint16 sustainedControllerFlagsRemapped = 0;
	Common::Point lightGunPos = Common::Point(0, 0);
};

struct GameState {
	GameState() : saveInfo(), conf(), script(MemMapping::MEM_SCRIPT_TEXT_LOCATION - MemMapping::MEM_SCRIPT_LOCATION, phase) {}
	int16 frameNo = 0;
	int16 frameState = 0;
	int16 modFinish = 0;
	int16 modPhaseTop = 0;
	int16 modPhaseSub = 0;
	int16 counter = 0;
	int16 modIndex = 0;
	int16 menuSelect = 0;
	int16 pendingSaveLoad = 0;
	int16 prologue = 0;
	int16 phase = 0;
	int16 updateFlags = 0;
	int16 aseq = 0;
	uint32 totalPlayTime = 0;
	SaveInfo saveInfo;
	Config conf;
	Script script;
	InputState input;
};

} // End of namespace Snatcher

#endif // SNATCHER_STATE_H

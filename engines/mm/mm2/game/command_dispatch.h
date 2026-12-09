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
 */

#ifndef MM_MM2_GAME_COMMAND_DISPATCH_H
#define MM_MM2_GAME_COMMAND_DISPATCH_H

#include "common/scummsys.h"

namespace MM {
namespace MM2 {
namespace Game {

enum PlayCommandAction {
	kPlayRefreshStatus, kPlayQuitConfirmation, kPlayBashDoor, kPlayGameOptions,
	kPlayDismissHireling, kPlayReorderParty, kPlayShowMap, kPlaySetPageZero,
	kPlayDrawIndoorPanel, kPlayDrawOutdoorPanel, kPlaySetPageOne,
	kPlayCharacterDetails, kPlayDrawPartyList, kPlayRest, kPlayScreenReset,
	kPlaySearch, kPlayUnlockDoor, kPlayTurn, kPlayMove, kPlayAdvanceTime
};

class PlayCommandServices {
public:
	virtual ~PlayCommandServices() {}
	virtual bool isCommandPending() const { return false; }
	virtual bool performPlayCommandAction(PlayCommandAction action, uint16 argument) = 0;
};

bool finishPlayCommand(uint16 key, byte *resident, PlayCommandServices &services);
bool dispatchPlayCommand(uint16 key, byte *resident, uint residentSize, PlayCommandServices &services);

} // namespace Game
} // namespace MM2
} // namespace MM

#endif

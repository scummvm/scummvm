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

#include "mm/mm2/data/resident.h"
#include "common/endian.h"
#include "mm/mm2/game/command_dispatch.h"

namespace MM {
namespace MM2 {
namespace Game {

bool finishPlayCommand(uint16 key, byte *resident, PlayCommandServices &services) {
	if (key == 'R') {
		if (!services.performPlayCommandAction(kPlayScreenReset, 0))
			return false;
		resident[Data::kCheckTileEvent] = 1;
		resident[Data::kStatusMessageVisible] = 1;
	} else if (key >= '1' && key <= '8') {
		return services.performPlayCommandAction(kPlaySetPageZero, 0) &&
			services.performPlayCommandAction(kPlayDrawPartyList, 0) &&
			services.performPlayCommandAction(kPlaySetPageOne, 0);
	}
	return true;
}

bool dispatchPlayCommand(uint16 key, byte *resident, uint residentSize, PlayCommandServices &services) {
	if (!resident || residentSize <= Data::kCheckTileEvent)
		return false;
	switch (key) {
	case 0x11:
		return services.performPlayCommandAction(kPlayQuitConfirmation, 0);
	case 'B':
		return services.performPlayCommandAction(kPlayBashDoor, 0);
	case 'C':
		if (!services.performPlayCommandAction(kPlayRefreshStatus, 0))
			return false;
		return services.performPlayCommandAction(kPlayGameOptions, 0);
	case 'D':
		return services.performPlayCommandAction(kPlayDismissHireling, 0);
	case 'E':
		if (!services.performPlayCommandAction(kPlayRefreshStatus, 0))
			return false;
		return services.performPlayCommandAction(kPlayReorderParty, 0);
	case 'M':
		if (!services.performPlayCommandAction(kPlayRefreshStatus, 0))
			return false;
		return services.performPlayCommandAction(kPlayShowMap, 0);
	case 'O':
	case 'P':
		if ((key == 'O' && resident[Data::kPanelMode] == Data::kProtectionPanel) || (key == 'P' && resident[Data::kPanelMode] == Data::kOptionsPanel)) {
			if (!services.performPlayCommandAction(kPlaySetPageZero, 0))
				return false;
			const PlayCommandAction panel = key == 'O' ? kPlayDrawIndoorPanel : kPlayDrawOutdoorPanel;
			if (!services.performPlayCommandAction(panel, 0))
				return false;
			return services.performPlayCommandAction(kPlaySetPageOne, 0);
		}
		break;
	case 'Q':
		if (!services.performPlayCommandAction(kPlayRefreshStatus, 0))
			return false;
		return services.performPlayCommandAction(kPlayCharacterDetails, key);
	case 'R':
		if (!services.performPlayCommandAction(kPlayRest, 0))
			return false;
		return services.isCommandPending() || finishPlayCommand(key, resident, services);
	case 'S':
		return services.performPlayCommandAction(kPlaySearch, 0);
	case 'U':
		return services.performPlayCommandAction(kPlayUnlockDoor, 0);
	case 0xf0:
	case 0xf1:
		if (!services.performPlayCommandAction(kPlayRefreshStatus, 0))
			return false;
		if (!services.performPlayCommandAction(kPlayTurn, key))
			return false;
		resident[Data::kCheckTileEvent] = 1;
		break;
	case 0xf2:
	case 0xf3:
		if (!services.performPlayCommandAction(kPlayMove, key))
			return false;
		return services.performPlayCommandAction(kPlayAdvanceTime, 1);
	default:
		if (!services.performPlayCommandAction(kPlayRefreshStatus, 0))
			return false;
		if (key > 0x30 && key <= uint16(READ_LE_UINT16(resident + Data::kPartyCount) + 0x30)) {
			if (!services.performPlayCommandAction(kPlayCharacterDetails, key))
				return false;
			return services.isCommandPending() || finishPlayCommand(key, resident, services);
		}
		break;
	}
	return true;
}

} // namespace Game
} // namespace MM2
} // namespace MM

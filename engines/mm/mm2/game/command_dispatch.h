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

#ifndef MM_MM2_GAME_COMMAND_DISPATCH_H
#define MM_MM2_GAME_COMMAND_DISPATCH_H

#include "common/scummsys.h"

namespace MM {
namespace MM2 {
namespace Game {

/**
 * Operations dispatched by exploration keys and by commands that resume after a wait.
 */
enum PlayCommandAction {
	kPlayRefreshStatus,    ///< Update the status area.
	kPlayQuitConfirmation, ///< Ask before leaving the game.
	kPlayBashDoor,         ///< Try to force the door ahead.
	kPlayGameOptions,      ///< Open the controls panel.
	kPlayDismissHireling,  ///< Choose a hireling to dismiss.
	kPlayReorderParty,     ///< Exchange party positions.
	kPlayShowMap,          ///< Open the expanded map.
	kPlaySetPageZero,      ///< Select the visible screen for drawing.
	kPlayShowOptions,      ///< Show the command list.
	kPlayShowProtection,   ///< Show active protections.
	kPlaySetPageOne,       ///< Select the back page for drawing.
	kPlayCharacterDetails, ///< Open the member sheet or quick reference.
	kPlayDrawPartyList,    ///< Refresh the party rows.
	kPlayRest,             ///< Ask to rest at the current location.
	kPlayScreenReset,      ///< Restore the play screen.
	kPlaySearch,           ///< Search the current square.
	kPlayUnlockDoor,       ///< Attempt to pick the door lock.
	kPlayTurn,             ///< Rotate the party.
	kPlayMove,             ///< Step forward or backward.
	kPlayAdvanceTime       ///< Advance game time after the command.
};

/**
 * Operations requested by exploration commands that need the active session.
 */
class PlayCommandServices {
public:
	/**
	 * Allow a play command provider to be destroyed through this interface.
	 */
	virtual ~PlayCommandServices() {}

	/**
	 * Return whether a view must finish the command before play can resume.
	 */
	virtual bool isCommandPending() const { return false; }

	/**
	 * Execute a command operation with its action-specific argument and report whether it was handled.
	 */
	virtual bool performPlayCommandAction(PlayCommandAction action, uint16 argument) = 0;
};

/**
 * Dispatch a normalized play key to one or more services. Defer rest and character display
 * cleanup while their views are pending.
 */
bool dispatchPlayCommand(uint16 key, byte *resident, uint residentSize, PlayCommandServices &services);

/**
 * Restore the display after rest or a numbered character selection. Rest also requests a tile
 * check and marks the status message visible.
 */
bool finishPlayCommand(uint16 key, byte *resident, PlayCommandServices &services);

} // namespace Game
} // namespace MM2
} // namespace MM

#endif

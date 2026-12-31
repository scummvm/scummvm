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

#ifndef MM_MM2_GAME_TURN_H
#define MM_MM2_GAME_TURN_H

#include "common/scummsys.h"
#include "mm/mm2/game/command_dispatch.h"
#include "mm/mm2/game/encounter_rules.h"

namespace MM {
namespace MM2 {
namespace Game {

/**
 * Increment the persistent party death counter.
 */
void recordPartyDeath(byte *state);

/**
 * Select the recorded inn map without changing the party's coordinates.
 */
void returnPartyToInn(byte *state);

/**
 * Operations requested by turn processing and performed by the active play session.
 */
enum PlayLoopAction {
	kLoopResumeAfterDeath, ///< Continue after the party loss view.
	kLoopDrawView,         ///< Render the first-person scene.
	kLoopCopyView,         ///< Copy the rendered scene.
	kLoopDrawAutomap,      ///< Draw the automap panel.
	kLoopCopyAutomap,      ///< Copy the automap to the display.
	kLoopPageZero,         ///< Select the screen page.
	kLoopDrawFacing,       ///< Update the direction indicator.
	kLoopPageOne,          ///< Select the back page.
	kLoopProcessTileEvent, ///< Run the event at the occupied tile.
	kLoopSearch,           ///< Start the search interaction.
	kLoopDirtyRegions,     ///< Repaint regions marked by game logic.
	kLoopRefreshStatus     ///< Update the play status display.
};

/**
 * Carries out the actions selected by the turn logic.
 */
class PlayLoopServices {
public:
	/**
	 * Allow a turn dispatcher to be released through the loop interface.
	 */
	virtual ~PlayLoopServices() {}

	/**
	 * Report whether a child view has taken control of the current turn.
	 */
	virtual bool isTurnSuspended() const = 0;

	/**
	 * Perform a display or event operation with its optional argument and report success.
	 */
	virtual bool performPlayLoopAction(PlayLoopAction action, uint16 argument = 0) = 0;
};

/**
 * Refresh a changed scene, check for encounters and process tile events unless a view
 * intervenes. Report the need for command input separately from success.
 */
bool beginLivingTurn(byte *resident, uint residentSize, PlayLoopServices &loop,
		PlayEncounterServices &encounters, bool &needsInput);

/**
 * Start a normal turn with a party survival check. When resuming at input after a load, skip
 * death, encounter and tile processing.
 */
bool beginPlayTurn(byte *resident, uint residentSize, PlayLoopServices &loop,
			PlayEncounterServices &encounters, bool resumeAtInput, bool &needsInput);

/**
 * Process requested events on marked tiles, then handle the automatic treasure search. Return
 * successfully without requesting input if a child view takes over.
 */
bool continueTileEvents(byte *resident, uint residentSize, PlayLoopServices &loop, bool &needsInput);

/**
 * Clear the exit and travel indicators and report whether an active party member can accept input.
 */
bool endTileEvents(byte *resident, uint residentSize, bool &needsInput);

/**
 * Request a tile check and refresh status after travel if the party can still act.
 */
bool finishPlayTurn(byte *resident, uint residentSize, PlayLoopServices &loop);

/**
 * Normalize a nonzero key, redraw dirty regions and dispatch the command on the back page. A
 * zero key requires no action.
 */
bool runPlayCommand(byte *resident, uint residentSize, PlayLoopServices &loop,
			PlayCommandServices &commands, uint16 key);

} // namespace Game
} // namespace MM2
} // namespace MM

#endif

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

#ifndef MM_MM2_VIEWS_PLAY_RUNTIME_SERVICES_H
#define MM_MM2_VIEWS_PLAY_RUNTIME_SERVICES_H

#include "mm/mm2/game/command_dispatch.h"
#include "mm/mm2/game/encounter_rules.h"
#include "mm/mm2/game/turn.h"
#include "mm/mm2/maps/navigation.h"

namespace MM {
namespace MM2 {

class MM2Engine;

/**
 * Connects turn, movement and encounter rules to the play session that owns it.
 */
class RuntimeServices : public Game::PlayLoopServices, public Game::PlayEncounterServices,
		public Game::PlayCommandServices, public Maps::MovementServices {
public:
	MM2Engine &engine;             ///< Session supplying the active party, map and views.
	const char *missing = nullptr; ///< Diagnostic for a failed play operation, or null when none was recorded.

	/**
	 * Borrow the current engine for the lifetime of the play turn services.
	 */
	explicit RuntimeServices(MM2Engine &owner);

	/**
	 * Show the indexed obstruction message on the front page and mark it visible. Unknown reasons
	 * are fatal.
	 */
	void drawBlockedMessage(int16 reason);

	/**
	 * Defer the boundary check and scene refresh request until the movement sound finishes.
	 */
	void finishPartyTurn(byte *resident) override;

	/**
	 * Return the resident movement obstruction code or -1 for a clear path. Invalid map state is fatal.
	 */
	int16 getBlockReason() override;

	/**
	 * Defer command cleanup while another view has focus.
	 */
	bool isCommandPending() const override { return isTurnSuspended(); }

	/**
	 * Return whether focus has left the session's play view.
	 */
	bool isTurnSuspended() const override;

	/**
	 * Route a command and its key or action argument to the play view and propagate its result.
	 */
	bool performPlayCommandAction(Game::PlayCommandAction action, uint16 argument) override;

	/**
	 * Dispatch a turn operation to the play view, passing through any display argument and failure.
	 */
	bool performPlayLoopAction(Game::PlayLoopAction action, uint16 argument) override;

	/**
	 * Play the walking effect without scheduling an additional boundary check.
	 */
	void playMovementSound() override;

	/**
	 * Present the protection panel on page zero and return drawing to page one.
	 */
	void redrawEffectPanel() override;

	/**
	 * Present the updated protection panel after a light change, leaving the front page selected.
	 */
	bool redrawLightEffectPanel();

	/**
	 * Rebuild the full or partial scene after the lost party returns to the map entry point.
	 */
	bool redrawScreen() override;

	/**
	 * Refresh the lost party's surroundings. A failed transition raises an engine error instead of
	 * returning false.
	 */
	bool refreshBoundary() override;

	/**
	 * Recompute sight lines or load a neighboring map at the wrapped coordinates. A failed refresh
	 * or transition is fatal.
	 */
	void refreshMapBoundary() override;

	/**
	 * Display the obstruction and switch back to the drawing page after the blocked movement sound.
	 */
	void showBlockedMessage(int16 reason) override;

	/**
	 * Open the lost-party recovery view to await acknowledgement before relocation.
	 */
	bool showLostMessageAndWait() override;

	/**
	 * Start the encounter dialog. Preserve an existing failure reason or supply a combat
	 * diagnostic if opening fails.
	 */
	bool startEncounter() override;
};

} // namespace MM2
} // namespace MM

#endif

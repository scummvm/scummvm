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

#ifndef MM_MM2_VIEWS_PLAY_H
#define MM_MM2_VIEWS_PLAY_H

#include "common/ptr.h"
#include "common/queue.h"
#include "mm/mm2/game/command_dispatch.h"
#include "mm/mm2/views/play/map_view.h"
#include "mm/mm2/views/play/modal.h"
#include "mm/mm2/views/play/monster_animation.h"
#include "mm/mm2/views/play/panels.h"
#include "mm/mm2/views/play/runtime_services.h"
#include "mm/mm2/views/play/script_services.h"

namespace MM {
namespace MM2 {
namespace Views {

/**
 * Owns the exploration turn and its map and panel views. A child view can
 * take focus while the turn waits for its result.
 */
class PlayView : public PlayInput {
public:
	uint32 keymaps() const override { return KBMODE_PLAY | KBMODE_PARTY | KBMODE_TACTICS | KBMODE_QUICK; }

	MapView _mapView;                                  ///< Child view that renders the scene and automap.
	Common::ScopedPtr<RuntimeServices> _playServices;  ///< Owned bridge from movement and turn rules to this session.
	Common::ScopedPtr<ScriptServices> _scriptServices; ///< Owned bridge from map scripts to the active views.
	PlayPanelsView _panels;                            ///< Child view for the party, status and command panels.

	/**
	 * Create the play input target and attach its map and panel views.
	 */
	PlayView() : PlayInput("Play"), _mapView(this), _panels(this) {}

	/**
	 * Append an event for later translation into a play command.
	 */
	void bufferEvent(const Common::Event &event) { _input.push(event); }

	/**
	 * Look ahead for a translatable key without consuming it or advancing replay accounting.
	 */
	bool hasPendingKey();

	/**
	 * Consume buffered events in order, returning the first translated key or zero if none remains.
	 */
	uint16 pollKey();

	/**
	 * Discard the lookahead buffer, counting its events for replay only if consumed is true.
	 */
	void clearPeeked(bool consumed);

	/**
	 * Paint a pending frame in panel, map and side panel order.
	 */
	void draw() override;

	/**
	 * Return the selected party to the map. Return false on
	 * cancellation, quit or failure to restore the party.
	 */
	bool finishInnSelection(bool selected);

	/**
	 * Return whether the turn is waiting for a player command.
	 */
	bool isWaitingForKey() const { return _phase == kWaitForKey; }

	/**
	 * Return the animation service shared by encounters, searches and scripts.
	 */
	MonsterAnimationServices &monsterAnimation() { return _monsterAnimation; }

	/**
	 * Run the movement continuation after the sound effect and advance one tick if the move
	 * deferred its time cost.
	 */
	template<class F>
	void movementEffect(int16 effect, const F &resume) {
		playEffect(effect, [this, resume]() {
			resume();
			if (!_advanceAfterMove)
				return true;
			_advanceAfterMove = false;
			return processCommand(Game::kPlayAdvanceTime, 1);
		});
	}

	/**
	 * Reload the roster for mode 1 or synchronize it for mode 0, release scene resources and open
	 * party selection for the current town.
	 */
	bool openInnSelection(byte mode);

	/**
	 * Dispatch a command action and its action-specific argument. Report failure if the operation
	 * cannot be performed.
	 */
	bool processCommand(Game::PlayCommandAction action, uint16 argument);

	/**
	 * Dispatch a turn request to the display, tile event or recovery views. The facing request
	 * uses the argument as a character code.
	 */
	bool processPlayLoopAction(Game::PlayLoopAction action, uint16 argument);

	/**
	 * Prepare the requested frame and scene, drawing directly when another view has focus.
	 */
	void rebuildScreen(PlayPanelsView::Frame frame);

	/**
	 * Advance play unless already stepping. Report unimplemented operations as fatal errors
	 * outside shutdown.
	 */
	bool tick() override;

private:
	friend class MM2::RuntimeServices; ///< Handles map crossings and the lost-party redraw from the turn loop.
	friend class MM2::ScriptServices;  ///< Resumes play after scripted rest, map changes and Control Room events.

	/**
	 * Resume points for an exploration turn, including child views that temporarily take focus.
	 */
	enum Phase {
		kStartSession,   ///< Prepare a new or restored play session.
		kBeginTurn,      ///< Begin processing the next party turn.
		kAfterDeath,     ///< Resume after the party loss sequence.
		kAfterTileEvent, ///< Continue after a map event yields control back to play.
		kAfterSearch,    ///< Resume after the search view closes.
		kWaitForKey,     ///< Poll for a command while scene animation continues.
		kAfterCommand,   ///< Complete the command after its child view returns.
		kFinishTurn      ///< Finish the current turn before starting another.
	};
	uint16 _commandKey = 0;                     ///< Game key retained while dispatching a command.
	Phase _phase = kStartSession;               ///< Turn step to resume after a command or child view.
	Common::Queue<Common::Event> _input;        ///< Buffered events awaiting play input processing.
	Common::Array<Common::Event> _peeked;       ///< Events examined for pending keys and retained for later consumption.
	bool _stepping = false;                     ///< Prevent nested updates from advancing the same turn twice.
	bool _framePending = false;                 ///< A play frame has been requested but not yet drawn.
	bool _advanceAfterMove = false;             ///< Advance world time after the movement effect completes.
	uint32 _nextPollTick = 0;                   ///< Next command poll in game ticks relative to the engine timer origin.
	uint _pollsLeft = 0;                        ///< Command polls remaining before the next animation step.
	MonsterAnimationServices _monsterAnimation; ///< Renderer and frame data for the monster shown during play.

	/**
	 * Process queued input immediately only while waiting for a command outside a turn update.
	 */
	void inputReady() override;

	/**
	 * Supply the next absolute poll time in milliseconds only while awaiting an indoor command.
	 */
	bool nextInputPoll(uint32 &deadline) const override;

	/**
	 * Run turn phases until input, an effect or another view suspends play. Return false if a
	 * requested service fails.
	 */
	bool advance();

	/**
	 * Pass the rest interval in ticks to the play command that advances time.
	 */
	bool advanceRest(int16 ticks);

	/**
	 * Return a command or zero. Poll directly outdoors; indoors reset the schedule on the first
	 * poll and advance sprites between groups of polls.
	 */
	uint16 pollCommand(bool firstPoll);

	/**
	 * Load the map and arrival coordinates selected by the boundary check, returning whether the
	 * transition succeeded.
	 */
	bool processBoundaryTransition(const Maps::MapBoundaryResult &boundary);

	/**
	 * Ask the turn services to refresh the map boundary after a transition.
	 */
	bool readEvent(Common::Event &event);

	/**
	 * Pop the oldest queued event into the output argument, returning false for an empty queue.
	 */
	bool redrawPartyLost();

	/**
	 * Rebuild the full or partial lost-party display on the back page and present it. Return false
	 * on quit.
	 */
	void refreshPlayBoundary();

	/**
	 * Reload map resources and party state, then restore compatible display pages or redraw the
	 * location message. Clear the pending save on success.
	 */
	bool restorePendingSave();

	/**
	 * Request party recovery after a scripted death and relay any failed service to the script interpreter.
	 */
	bool resumeControlDeath();

	/**
	 * Load the initial map and events, display the first frame and prepare play input and services
	 * for the first tile check.
	 */
	void startPlaySession();

	/**
	 * Reload the roster into memory if storage is not ready; otherwise persist the resident
	 * roster. Return whether synchronization succeeded.
	 */
	bool syncControlRoster();
};

} // namespace Views
} // namespace MM2
} // namespace MM

#endif

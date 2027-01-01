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

#ifndef MM_MM2_MM2_H
#define MM_MM2_MM2_H

#include "common/array.h"
#include "common/events.h"
#include "common/hash-str.h"
#include "common/hashmap.h"
#include "common/ptr.h"
#include "common/rendermode.h"
#include "graphics/managed_surface.h"
#include "graphics/views/view.h"
#include "mm/mm.h"
#include "mm/mm2/data/play_state.h"
#include "mm/mm2/data/roster.h"
#include "mm/mm2/game/command_dispatch.h"
#include "mm/mm2/game/turn.h"
#include "mm/mm2/gfx/display_driver.h"
#include "mm/mm2/gfx/images.h"
#include "mm/mm2/gfx/text_window.h"
#include "mm/mm2/gfx/windows.h"
#include "mm/mm2/maps/events.h"
#include "mm/mm2/maps/map_data.h"
#include "mm/mm2/maps/navigation.h"
#include "mm/mm2/metaengine.h"
#include "mm/mm2/resources.h"
#include "mm/mm2/savegame.h"
#include "mm/mm2/screen.h"

namespace MM {
namespace MM2 {

class Sound;

namespace Gfx {

class ImageResource;
struct TextWindowState;

} // namespace Gfx

namespace Views {

class CharacterSheet;
class Combat;
class CommandDialog;
class Encounter;
class MapView;
class PartyOrder;
class PartyRecovery;
class PartySheet;
class PlayInput;
class PlayPanelsView;
class PlayView;
class Search;
class ServiceDialog;
class TilePrompt;
struct Views;

} // namespace Views

class RuntimeServices;
class ScriptServices;

/**
 * Owns the session, its resources and its views. Runs the event loop and coordinates saves.
 */
class MM2Engine : public MMEngine, public Graphics::Views::Events {
public:
	Sound *_sound = nullptr; ///< Owned sound system, created when the engine starts.

	/**
	 * Register this engine as the active session and select a 50 Hz view refresh rate.
	 */
	MM2Engine(OSystem *syst, const MightAndMagicGameDescription *gameDesc);

	/**
	 * Clear the active engine pointer and release the sound system.
	 */
	~MM2Engine() override;

	/**
	 * Allow loading from menus or between play commands unless a restore is already queued.
	 */
	bool canLoadGameStateCurrently(Common::U32String *msg = nullptr) override;

	/**
	 * Allow manual and automatic saves only at the play command prompt with no restore queued.
	 */
	bool canSaveGameStateCurrently(Common::U32String *msg = nullptr) override;

	/**
	 * Load a slot through the engine framework, or read the autosave directly and recover its play
	 * time from the extended header when present.
	 */
	Common::Error loadGameState(int slot) override;

	/**
	 * Validate the saved map, position, facing and party before queuing a restore. Return a read
	 * error for invalid data; interrupt an open menu on success.
	 */
	Common::Error loadGameStream(Common::SeekableReadStream *stream) override;

	/**
	 * Write the animation frame, resident state, render mode and screen pages in the same format
	 * for manual saves and autosaves. Return a write error outside the command prompt.
	 */
	Common::Error saveGameStream(Common::WriteStream *stream, bool isAutosave = false) override;

	/**
	 * Return true for a system quit or when a pending load must unwind a menu.
	 */
	bool shouldQuit() const override;

	/**
	 * Return the shared character display used by the menus.
	 */
	Views::CharacterSheet &characterSheet();

	/**
	 * Return the session's display pages, or null before graphics setup.
	 */
	DisplayPages *getScreen() const { return _viewScreen.get(); }

	/**
	 * Return the first-person renderer owned by the play view.
	 */
	Views::MapView &mapView();

	/**
	 * Mix the current hour, minute, second and hundredths into the startup random seed.
	 */
	void mixResidentSeedWithClock();

	/**
	 * Count a mapped action as a consumed input for replay synchronization.
	 */
	void noteActionConsumed(int action);

	/**
	 * Count action starts and non-repeating key presses other than Ctrl, Shift and Alt. If a
	 * replay seed is available, apply it to the active session or the startup seed.
	 */
	void noteInputConsumed(const Common::Event &event);

	/**
	 * Pass a consumed key through the same replay accounting as a key-down event.
	 */
	void noteKeyConsumed(const Common::KeyState &key);

	/**
	 * Return the play view's party and status panel renderer.
	 */
	Views::PlayPanelsView &panelsView();

	/**
	 * Provide mutable access to the resident bytes shared by play and event scripts.
	 */
	Common::Array<byte> &playResidentState() { return _playState.resident; }

	/**
	 * Return the session's play view, even when a dialog has focus.
	 */
	Views::PlayView &playView();

	/**
	 * Return the graphics mode used to select and decode resources.
	 */
	Common::RenderMode renderMode() const { return _resources.renderMode(); }

	/**
	 * Return the startup seed, distinct from the running game's resident seed.
	 */
	uint16 residentSeed() const { return _residentSeed; }

	/**
	 * Return the session's shared resource loader and caches.
	 */
	Resources &resources() { return _resources; }

	/**
	 * Return the roster shared by the inn, menus and play session.
	 */
	Roster &roster() { return _roster; }

	/**
	 * Build the target-specific roster filename, independent of numbered save slots.
	 */
	Common::String rosterSaveName() const;

	/**
	 * Replace the seed used to initialize the next resident state.
	 */
	void setResidentSeed(uint16 seed) { _residentSeed = seed; }

	/**
	 * Select a starting town and its predefined entry coordinates and facing.
	 */
	void setTownEntry(uint town) { _playState.setTownEntry(town); }

	/**
	 * Return the absolute system time in milliseconds when the requested timer ticks have elapsed.
	 */
	uint32 timerTickDeadline(uint16 ticks) const;

	/**
	 * Present the current display page to the backend.
	 */
	void updateScreen() { _viewScreen->update(); }

	/**
	 * Install the EGA play colors and override the frame and text colors for CGA.
	 */
	void applyPlayColors();

	/**
	 * Copy the named setup table into resident memory, raising a fatal error on failure.
	 */
	void applyResidentTable(const char *name);

	/**
	 * Prepare a new or restored session, populating resident memory and the roster before
	 * activating the map.
	 */
	void initializePlayState();

	/**
	 * Clear the 64 KiB resident block, seed the random generator and install spell, cursor,
	 * animation and gameplay tables.
	 */
	void initializeResident();

	/**
	 * Set the party position and map drawing tables, reset the event boundary and verify that the
	 * map attributes are available.
	 */
	void preparePlayMap();

	/**
	 * Extract the saved entry position and roster before loading map resources. Leave the full
	 * payload queued for the play view.
	 */
	void prepareRestore();

	/**
	 * Copy persistent state, character records and party order into resident memory and install
	 * the terrain tables.
	 */
	void syncPlayRoster();

protected:
	/** Clear held inn input before a pause can consume the release event. */
	void pauseEngineIntern(bool pause) override;

	/**
	 * Register the game directory with the resource search manager.
	 */
	void initializePath(const Common::FSNode &gamePath) override;

	/**
	 * Initialize graphics, sound and views, honor a startup save slot and run until the view stack
	 * empties or the engine quits.
	 */
	Common::Error run() override;

private:
	friend class RuntimeServices;       ///< Dispatches turn events using the resident state and registered views.
	friend class ScriptServices;        ///< Runs map events with access to the map cache, event blocks and random seed.
	friend class Views::CharacterSheet; ///< Uses the resident state, startup seed and resources for character display.
	friend class Views::Combat;         ///< Resolves combat against the current map and resident party.
	friend class Views::CommandDialog;  ///< Routes modal input through the session's play view.
	friend class Views::Encounter;      ///< Shares encounter state with play and opens the combat view.
	friend class Views::MapView;        ///< Renders the map using the active session's terrain and position.
	friend class Views::PartyOrder;     ///< Reorders party slots through the public resident state accessor.
	friend class Views::PartyRecovery;  ///< Checks the inn's party selection when resuming play.
	friend class Views::PartySheet;     ///< Consults the current map data for character actions.
	friend class Views::PlayInput;      ///< Forwards buffered events to the registered play view.
	friend class Views::PlayPanelsView; ///< Draws the party and status panels from the active play state.
	friend class Views::PlayView;       ///< Applies queued restores and coordinates the map and event caches.
	friend class Views::Search;         ///< Uses the play view's services to resolve chest searches.
	friend class Views::ServiceDialog;  ///< Marks animation input polls for replay diagnostics.
	friend class Views::TilePrompt;     ///< Schedules prompt updates relative to the engine timer origin.

	/**
	 * Distinguishes an empty event queue from a dispatched event and a quit request.
	 */
	enum class PollResult {
		idle,     ///< No event was available.
		received, ///< An event was received for dispatch.
		quit      ///< The loop must stop.
	};

	uint32 _keymaps = KBMODE_NONE;                   ///< Enabled action groups for the focused prompt.
	Views::Views *_views = nullptr;                   ///< Registry of the session's screens and dialogs.
	Resources _resources;                             ///< Game assets shared by menus and play.
	Common::ScopedPtr<DisplayPages> _viewScreen;      ///< Owns the screen and its off-screen drawing page.
	Roster _roster;                                   ///< Character records and persistent state used at the inn.
	Maps::MapData _mapData;                           ///< World data backing the map and event readers.
	PlayState _playState;                             ///< Resident game state and the current map caches.
	uint16 _residentSeed = 0x1739;                    ///< Initial random state used when setting up resident data.
	Maps::PlayEventBlocks _playEventBlocks{_mapData}; ///< Map and library event buffers backed by _mapData.
	bool _playSessionActive = false;                  ///< A play session is running rather than a startup menu.
	bool _menuLoadInterrupt = false;                  ///< Unwind the active menu to restore a save without quitting the engine.
	SavePayload _pendingRestore;                      ///< Save data awaiting the play view; empty resident data means no pending load.
	uint _consumedInputs = 0;                         ///< Index of the next consumed input in the optional replay seed list.
	bool _seedResyncLoaded = false;                   ///< The engine has already checked for a replay seed file.
	Common::Array<uint16> _seedResync;                ///< Optional random seeds in input consumption order.
	char _diskNumber = '3';                           ///< Original DOS disk label digit, initially 3.
	char _driveLetter = 'C';                          ///< Original DOS drive letter, initially C.
	uint32 _timerOrigin = 0;                          ///< System time in milliseconds corresponding to game tick zero.
	bool _serviceAnimationPoll = false;               ///< A service dialog is polling for input during monster animation.

	/**
	 * Return whether a validated resident image awaits restoration.
	 */
	bool hasPendingRestore() const { return !_pendingRestore.resident.empty(); }

	/**
	 * Select the resource render mode from the target configuration.
	 */
	void initRenderMode();

	/**
	 * Skip mouse events and process at most one other event. Distinguish an empty queue from a
	 * quit or return-to-launcher request.
	 */
	PollResult pollViewEvents();

	/**
	 * Run focused views, servicing sound and input deadlines independently of frame refresh. Clear
	 * the view stack on exit.
	 */
	void runViewLoop();

	/**
	 * Return whole game timer ticks since graphics initialization.
	 */
	uint64 timerTicks() const;

	/**
	 * Tick and present a frame when due, updating the next deadline in milliseconds. A zero
	 * deadline forces an immediate frame.
	 */
	void updateViewFrame(uint32 &nextFrame);
};

extern MM2Engine *g_engine; ///< Active MM2 engine used by views and services.

} // namespace MM2
} // namespace MM

#endif

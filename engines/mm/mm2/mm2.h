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

class MM2Engine : public MMEngine, public Graphics::Views::Events {
public:
	Sound *_sound = nullptr;

	MM2Engine(OSystem *syst, const MightAndMagicGameDescription *gameDesc);

	~MM2Engine() override;

	bool canLoadGameStateCurrently(Common::U32String *msg = nullptr) override;

	bool canSaveGameStateCurrently(Common::U32String *msg = nullptr) override;

	Common::Error loadGameState(int slot) override;

	Common::Error loadGameStream(Common::SeekableReadStream *stream) override;

	Common::Error saveGameStream(Common::WriteStream *stream, bool isAutosave = false) override;

	bool shouldQuit() const override;

	Views::CharacterSheet &characterSheet();

	DisplayPages *getScreen() const { return _viewScreen.get(); }

	Views::MapView &mapView();

	void mixResidentSeedWithClock();

	void noteActionConsumed(int action);

	void noteInputConsumed(const Common::Event &event);

	void noteKeyConsumed(const Common::KeyState &key);

	Views::PlayPanelsView &panelsView();

	Common::Array<byte> &playResidentState() { return _playState.resident; }

	Views::PlayView &playView();

	Common::RenderMode renderMode() const { return _resources.renderMode(); }

	uint16 residentSeed() const { return _residentSeed; }

	Resources &resources() { return _resources; }

	Roster &roster() { return _roster; }

	Common::String rosterSaveName() const;

	void setResidentSeed(uint16 seed) { _residentSeed = seed; }

	void setTownEntry(uint town) { _playState.setTownEntry(town); }

	uint32 timerTickDeadline(uint16 ticks) const;

	void updateScreen() { _viewScreen->update(); }

	void applyPlayColors();

	void applyResidentTable(const char *name);

	void initializePlayState();

	void initializeResident();

	void preparePlayMap();

	void prepareRestore();

	void syncPlayRoster();

protected:
	void initializePath(const Common::FSNode &gamePath) override;

	Common::Error run() override;

private:
	friend class RuntimeServices;
	friend class ScriptServices;
	friend class Views::CharacterSheet;
	friend class Views::Combat;
	friend class Views::CommandDialog;
	friend class Views::Encounter;
	friend class Views::MapView;
	friend class Views::PartyOrder;
	friend class Views::PartyRecovery;
	friend class Views::PartySheet;
	friend class Views::PlayInput;
	friend class Views::PlayPanelsView;
	friend class Views::PlayView;
	friend class Views::Search;
	friend class Views::ServiceDialog;
	friend class Views::TilePrompt;

	enum class PollResult { idle, received, quit };

	Views::Views *_views = nullptr;
	Resources _resources;
	Common::ScopedPtr<DisplayPages> _viewScreen;
	Roster _roster;
	Maps::MapData _mapData;
	PlayState _playState;
	uint16 _residentSeed = 0x1739;
	Maps::PlayEventBlocks _playEventBlocks{_mapData};
	bool _playSessionActive = false;
	bool _menuLoadInterrupt = false;
	SavePayload _pendingRestore;
	uint _consumedInputs = 0;
	bool _seedResyncLoaded = false;
	Common::Array<uint16> _seedResync;
	char _diskNumber = '3';
	char _driveLetter = 'C';
	uint32 _timerOrigin = 0;
	bool _serviceAnimationPoll = false;

	bool hasPendingRestore() const { return !_pendingRestore.resident.empty(); }

	void initRenderMode();

	PollResult pollViewEvents();

	void runViewLoop();

	uint64 timerTicks() const;

	void updateViewFrame(uint32 &nextFrame);
};

extern MM2Engine *g_engine;

} // namespace MM2
} // namespace MM

#endif

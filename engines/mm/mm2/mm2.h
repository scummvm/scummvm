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

#include "common/rendermode.h"
#include "common/array.h"
#include "common/events.h"
#include "common/hash-str.h"
#include "common/hashmap.h"
#include "common/ptr.h"
#include "graphics/managed_surface.h"
#include "graphics/views/view.h"
#include "mm/mm.h"
#include "mm/mm2/game/command_dispatch.h"
#include "mm/mm2/game/turn.h"
#include "mm/mm2/gfx/images.h"
#include "mm/mm2/gfx/text_window.h"
#include "mm/mm2/maps/events.h"
#include "mm/mm2/maps/map_data.h"
#include "mm/mm2/maps/navigation.h"
#include "mm/mm2/data/roster.h"
#include "mm/mm2/data/play_state.h"
#include "mm/mm2/resources.h"
#include "mm/mm2/savegame.h"
#include "mm/mm2/screen.h"
#include "mm/mm2/gfx/display_driver.h"
#include "mm/mm2/gfx/windows.h"
#include "mm/mm2/metaengine.h"

namespace MM {
namespace MM2 {

class Sound;
namespace Gfx {
class ImageResource;
struct TextWindowState;
}

namespace Views {
class Combat;
class Encounter;
class Search;
class PlayInput;
class PartySheet;
class PartyOrder;
class PartyRecovery;
class CommandDialog;
class ServiceDialog;
class TilePrompt;
class PlayView;
class MapView;
class PlayPanelsView;
class CharacterSheet;
struct Views;
}

class RuntimeServices;
class ScriptServices;

class MM2Engine : public MMEngine, public Graphics::Views::Events {
	friend class Views::CharacterSheet;
	friend class Views::Combat;
	friend class Views::Encounter;
	friend class Views::Search;
	friend class Views::PlayInput;
	friend class Views::PartySheet;
	friend class Views::PartyOrder;
	friend class Views::PartyRecovery;
	friend class Views::CommandDialog;
	friend class Views::ServiceDialog;
	friend class Views::TilePrompt;
	friend class Views::PlayView;
	friend class RuntimeServices;
	friend class ScriptServices;
	friend class Views::MapView;
	friend class Views::PlayPanelsView;
private:
	Views::Views *_views = nullptr;
	Resources _resources;
	Common::ScopedPtr<DisplayPages> _viewScreen;
	enum class PollResult { idle, received, quit };
	void runViewLoop();
	PollResult pollViewEvents();
	void updateViewFrame(uint32 &nextFrame);

	Roster _roster;
	Maps::MapData _mapData;
	PlayState _playState;
	uint16 _residentSeed = 0x1739;
	Maps::PlayEventBlocks _playEventBlocks{_mapData};
	bool _playSessionActive = false;
	bool _menuLoadInterrupt = false;
	SavePayload _pendingRestore;
	bool hasPendingRestore() const { return !_pendingRestore.resident.empty(); }
	uint _consumedInputs = 0;
	bool _seedResyncLoaded = false;
	Common::Array<uint16> _seedResync;
	char _diskNumber = '3';
	char _driveLetter = 'C';

	void initRenderMode();

	uint64 timerTicks() const;

	uint32 _timerOrigin = 0;
	bool _serviceAnimationPoll = false;

protected:
	void initializePath(const Common::FSNode &gamePath) override;
	Common::Error run() override;

public:
	Sound *_sound = nullptr;

	MM2Engine(OSystem *syst, const MightAndMagicGameDescription *gameDesc);
	~MM2Engine() override;
	bool canSaveGameStateCurrently(Common::U32String *msg = nullptr) override;
	bool canLoadGameStateCurrently(Common::U32String *msg = nullptr) override;
	Common::Error loadGameState(int slot) override;
	Common::Error saveGameStream(Common::WriteStream *stream, bool isAutosave = false) override;
	Common::Error loadGameStream(Common::SeekableReadStream *stream) override;

	bool shouldQuit() const override;

	void noteInputConsumed(const Common::Event &event);
	DisplayPages *getScreen() const { return _viewScreen.get(); }
	void updateScreen() { _viewScreen->update(); }
	Common::RenderMode renderMode() const { return _resources.renderMode(); }
	Resources &resources() { return _resources; }
	void mixResidentSeedWithClock();
	void noteKeyConsumed(const Common::KeyState &key);
	void noteActionConsumed(int action);
	Common::String rosterSaveName() const;
	Views::CharacterSheet &characterSheet();
	Roster &roster() { return _roster; }
	Views::MapView &mapView();
	Views::PlayView &playView();
	Views::PlayPanelsView &panelsView();
	Common::Array<byte> &playResidentState() { return _playState.resident; }
	void setTownEntry(uint town) { _playState.setTownEntry(town); }
	uint16 residentSeed() const { return _residentSeed; }
	void setResidentSeed(uint16 seed) { _residentSeed = seed; }
	uint32 timerTickDeadline(uint16 ticks) const;

	void applyResidentTable(const char *name);
	void initializePlayState();
	void prepareRestore();
	void initializeResident();
	void syncPlayRoster();
	void preparePlayMap();
	void applyPlayColors();
};

extern MM2Engine *g_engine;

} // namespace MM2
} // namespace MM

#endif

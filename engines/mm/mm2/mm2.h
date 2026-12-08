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
#include "mm/mm2/data/spell_data.h"
#include "mm/mm2/gfx/resources.h"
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
class CommandDialog;
class TilePrompt;
class Play;
class MapView;
class PlayPanels;
struct Dialogs;
}

class RuntimeServices;
class ScriptServices;
class MonsterAnimationServices;

class MM2Engine : public MMEngine, public Graphics::Views::Events {
	friend class Views::Combat;
	friend class Views::Encounter;
	friend class Views::Search;
	friend class Views::PlayInput;
	friend class Views::CommandDialog;
	friend class Views::TilePrompt;
	friend class Views::Play;
	friend class RuntimeServices;
	friend class ScriptServices;
	friend class MonsterAnimationServices;
	friend class Views::MapView;
	friend class Views::PlayPanels;
private:
	Views::Dialogs *_views = nullptr;

	Common::RenderMode _renderMode = Common::kRenderEGA;
	Gfx::Resources _resources;
	SpellData _spellData;
	Roster _roster;
	ItemNames _itemNames;
	Maps::MapData _mapData;
	PlayState _playState;
	uint16 _residentSeed = 0x1739;
	Maps::PlayEventBlocks _playEventBlocks{_mapData};
	Graphics::ManagedSurface _playDisplayPage;
	byte _activeDisplayPage = 0;
	Common::Array<Common::Event> _playBufferedEvents;
	bool _peekingInput = false;
	bool _playSessionActive = false;
	bool _menuLoadInterrupt = false;
	Common::Array<byte> _pendingSaveState;
	Common::Array<byte> _pendingSavePages;
	byte _pendingSaveRenderMode = 0;
	byte _pendingSaveFrame = 1;
	uint _consumedInputs = 0;
	bool _seedResyncLoaded = false;
	Common::Array<uint16> _seedResync;
	char _diskNumber = '3';
	char _driveLetter = 'C';
	bool _menuCtrlDown = false;

	void initRenderMode();
	void writeDisplayPixels(const byte *pixels, uint pitch, int x, int y, int width, int height);
	bool scrollPlayTextWindow(byte left, byte top, byte right, byte bottom, byte background);
	void waitTimerTicks(uint16 ticks);
	uint64 timerTicks() const;
	int waitMenuKey(bool allowEnter = true);
	void setActiveDisplayPage(int16 page);
	void copyDisplayPage(int16 source, int16 destination);
	void copyDisplayPageRect(int16 source, int16 destination, int16 left, int16 top, int16 right,
		int16 bottom);
	void drawCharacterItemList(uint slot, uint firstItemOffset, uint firstChargeOffset,
		uint col);
	void drawMenu2SpellGrid(const byte *record);
	void showMenu2SpellGrid(const byte *record, bool inPlay);
	uint16 pollPlayKeyboard(bool pump = true);
	uint16 waitPlayKeyboard(uint16 count);
	uint16 getKeyInRangeOrEscape(byte first, byte last);
	bool isPlayKeyPending();
	void playGameSound(int16 effect);
	Gfx::MonsterAnimationResource _playScriptMonster;
	Common::Array<byte> _encounterMonsters;
	byte _encounterDisplayMode = 0;
	Common::ScopedPtr<RuntimeServices> _playServices;
	Common::ScopedPtr<Gfx::DisplayDriver> _displayDriver;
	Common::ScopedPtr<Gfx::Windows> _windows;
	uint32 _timerOrigin = 0;
	uint16 _mainTextWindow = 0;
	uint16 _mainGraphicsWindow = 0;
	uint16 _spellWindow = 0;

	bool initializeWindows();
	Gfx::Windows &windows();
	Common::ScopedPtr<ScriptServices> _scriptServices;
	Common::ScopedPtr<MonsterAnimationServices> _monsterAnimationServices;

	bool drawTrapFrame(uint16 frame, uint16 x, uint16 y);
	bool animateMonsterInput(uint16 &key);
	void freeMonsterFrames();
	bool prepareMonsterAnimation(byte image);
	bool animatePlayInput(uint16 &key);
	bool processBoundaryTransition(const Maps::MapBoundaryResult &boundary);
	void refreshPlayBoundary();
	bool syncControlRoster();
	bool selectInnParty(byte mode);
	bool showPartyLost();
	bool redrawPartyLost();
	bool advanceRest(int16 ticks);
	bool processPlayLoopAction(Game::PlayLoopAction action, uint16 argument);
	bool resumeControlDeath();
	void startPlaySession();
	bool restorePendingSave();

protected:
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

	bool shouldQuit() const override {
		return Engine::shouldQuit() || _menuLoadInterrupt;
	}
	bool startPendingMenuLoad();

	bool pollEngineEvent(Common::Event &event, bool pump = true);
	void noteInputConsumed(const Common::Event &event);
	Common::RenderMode renderMode() const { return _renderMode; }
	Common::Path getImageResourceName(const char *name) const;
	void drawSurface(const Graphics::ManagedSurface &surface, int x, int y,
		const Graphics::ManagedSurface *mask = nullptr, bool updateScreen = true);
	void drawTextAt(uint textX, uint textY, const Common::String &text, byte color,
		bool updateScreen = true);
	void drawTextAt(uint textX, uint textY, const Common::String &text, byte color,
		byte background, bool updateScreen);
	void drawText(uint col, uint row, const Common::String &text, byte color,
		bool updateScreen = true);
	void drawText(uint col, uint row, const Common::String &text, byte color,
		byte background, bool updateScreen);
	void drawCenteredText(uint row, const Common::String &text, byte color,
		bool updateScreen = true);
	void drawCenteredTextOpaque(uint row, const Common::String &text, byte color);
	void drawImageFrame(const Gfx::ImageFrame &frame, int16 x, int16 y, bool masked = true,
		bool updateScreen = false);
	void fillPixelRectInclusive(int x1, int y1, int x2, int y2, byte color);
	void mixResidentSeedWithClock();
	void noteKeyConsumed(const Common::KeyState &key);
	void noteActionConsumed(int action);
	Common::String rosterSaveName() const;
	void drawSurfaceClipped(const Graphics::ManagedSurface &surface, int x, int y,
		const Common::Rect &clip, const Graphics::ManagedSurface *mask = nullptr,
		bool updateScreen = true);
	bool drawPlayWrappedText(const char *text, byte left, byte top, byte right, byte bottom,
		byte column, byte row, byte alignment, byte color, byte background,
		Gfx::TextWindowState *result = nullptr);
	void xorPixelRectInclusive(int x1, int y1, int x2, int y2, byte color);
	void clearMenu2Cells(uint x1, uint y1, uint x2, uint y2);
	void drawMenu2RosterList(uint bank, uint filter);
	void drawMenu2CharacterDetail(uint key, uint slot);
	Roster &roster() { return _roster; }
	Views::MapView &mapView();
	Views::PlayPanels &panels();
	void swapDisplayPages(int16 first, int16 second);
	Common::Array<byte> &playResidentState() { return _playState.resident; }
	void setTownEntry(uint town) { _playState.setTownEntry(town); }
	void openSpellBook(const byte *record);
	void closeSpellBook(bool inPlay);
	uint16 residentSeed() const { return _residentSeed; }
	void setResidentSeed(uint16 seed) { _residentSeed = seed; }
	uint32 timerTickDeadline(uint16 ticks) const;

	void sleepMillis(uint32 millis);

	void pumpViewEvents();

	SpellData &spellData() { return _spellData; }


	void applyResidentTable(const char *name);
	void drawCharacterFrame(byte color);
	void drawTextHorizontalBorder(uint left, uint right, uint row, byte color);
	void drawTextVerticalBorder(uint top, uint bottom, uint col, byte color);
	uint16 readKeyWithAnimation();
	byte readKeyInRangeOrEscape(byte first, byte last);
	void handleTwoSlotPrompt(byte lastSlotKey, byte initialSlot, byte &firstSlot, byte &secondSlot);
};

extern MM2Engine *g_engine;

} // namespace MM2
} // namespace MM

#endif

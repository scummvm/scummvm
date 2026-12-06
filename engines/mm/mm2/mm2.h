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
#include "common/queue.h"
#include "common/ptr.h"
#include "graphics/managed_surface.h"
#include "graphics/views/view.h"
#include "mm/mm.h"
#include "mm/mm2/formats/images.h"
#include "mm/mm2/formats/monster_record.h"
#include "mm/mm2/formats/world.h"
#include "mm/mm2/gfx/display_driver.h"
#include "mm/mm2/gfx/windows.h"
#include "mm/mm2/metaengine.h"

namespace MM {
namespace MM2 {

class Sound;
namespace Formats {
class ImageResource;
struct TextWindowState;
}

namespace Views {
struct ScreenViews;
}

class RuntimeServices;
class ScriptServices;
class MonsterAnimationServices;

class MM2Engine : public MMEngine, public Graphics::Views::Events {
	friend class Views::ScreenViews;
	friend class RuntimeServices;
	friend class ScriptServices;
	friend class MonsterAnimationServices;
private:
	Views::ScreenViews *_views = nullptr;
	Common::Queue<Common::Event> _engineEvents;

	Common::RenderMode _renderMode = Common::kRenderEGA;
	Common::Array<byte> _fontData;
	Common::Array<byte> _spellMetadata;
	Common::Array<byte> _menu2Roster;
	Common::Array<byte> _menu2PersistentState;
	Common::Array<Common::String> _menu2ItemNames;
	Common::Array<uint> _menu2PartySlots;
	Formats::WorldData _worldData;
	Common::Array<byte> _playResidentState;
	uint16 _residentSeed = 0x1739;
	byte _playMap = 0;
	byte _playX = 0;
	byte _playY = 0;
	byte _playFacing = 'N';
	byte _playVisualLayer[256] = {};
	byte _playCollisionLayer[256] = {};
	byte _playAdjacentLayers[4][256] = {};
	byte _playLookahead[3][4] = {};
	byte _playVisibleSprites[20] = {};
	byte _playEventTile = 0;
	Formats::PlayEventBlocks _playEventBlocks{_worldData};
	byte _playAnimationFrame = 1;
	Graphics::ManagedSurface _playDisplayPage;
	byte _activeDisplayPage = 0;
	Common::Array<Common::Event> _playBufferedEvents;
	bool _peekingInput = false;
	bool _playSessionActive = false;
	bool _playSavePoint = false;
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
	uint _menuTextCursorCol = 0;
	uint _menuTextCursorRow = 0;
	uint _menuPromptFrame = 0;
	uint32 _menuPromptNextMillis = 0;
	bool _menuCtrlDown = false;

	Common::Path getImageResourceName(const char *name) const;
	Common::String menu2RosterSaveName() const;
	void initRenderMode();
	bool loadFont();
	void drawSurface(const Graphics::ManagedSurface &surface, int x, int y,
		const Graphics::ManagedSurface *mask = nullptr, bool updateScreen = true);
	void writeDisplayPixels(const byte *pixels, uint pitch, int x, int y, int width, int height);
	void drawSurfaceClipped(const Graphics::ManagedSurface &surface, int x, int y,
		const Common::Rect &clip, const Graphics::ManagedSurface *mask = nullptr,
		bool updateScreen = true);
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
	bool drawPlayWrappedText(const char *text, byte left, byte top, byte right, byte bottom,
		byte column, byte row, byte alignment, byte color, byte background,
		Formats::TextWindowState *result = nullptr);
	bool scrollPlayTextWindow(byte left, byte top, byte right, byte bottom, byte background);
	bool delayWithInput(uint32 millis);
	bool delayTimerTicks(uint32 ticks);
	void waitTimerTicks(uint16 ticks);
	KeybindingAction waitMenuFrame(uint32 ticks);
	KeybindingAction waitMenuAction();
	void animateMenuPromptCursor(bool eraseOnly = false);
	int waitMenuKey(bool allowEnter = true);
	int waitMenuKeyInRange(int first, int last);
	Common::String readMenuText(uint col, uint row, uint maxLen);
	KeybindingAction pollMenuAction();
	KeybindingAction waitForEscape();
	void drawMasterTitle(const Formats::ImageResource &master, bool animate);
	void drawMainMenuStatic();
	void drawMainMenuGlobe(const Formats::ImageResource &globe, uint frameIndex);
	void showAboutBookTwo();
	void showCopyDisk(const Formats::ImageResource &disk);
	void drawImageFrame(const Formats::ImageFrame &frame, int16 x, int16 y, bool masked = true,
		bool updateScreen = false);
	void setActiveDisplayPage(int16 page);
	void copyDisplayPage(int16 source, int16 destination);
	void copyDisplayPageRect(int16 source, int16 destination, int16 left, int16 top, int16 right,
		int16 bottom);
	void swapDisplayPages(int16 first, int16 second);
	void fillPixelRectInclusive(int x1, int y1, int x2, int y2, byte color);
	void xorPixelRectInclusive(int x1, int y1, int x2, int y2, byte color);
	void clearMenu2Cells(uint x1, uint y1, uint x2, uint y2);
	void drawMenu2Static();
	void drawMenu2Books(const Formats::ImageResource &book, uint frameIndex);
	void loadMenu2Roster();
	uint menu2RosterOffset(uint slot) const;
	int findMenu2FreeRosterSlot() const;
	bool isRosterSlotOccupied(uint slot) const;
	Common::String menu2RosterName(uint slot) const;
	Common::String menu2RosterNameField(uint slot) const;
	byte menu2RosterLocation(uint slot) const;
	void loadMenu2ItemNames();
	void checkClassEligibility(const byte stats[7], byte eligible[8]) const;
	void rollMenu2Attributes(byte stats[7], byte eligible[8]);
	void mixResidentSeedWithClock();
	void drawMenu2CreateOptions();
	void drawRolledAttributes(const byte stats[7], const byte *eligible);
	void drawDiceThrowAnimation(const Formats::ImageResource &throwResource);
	void setupNewCharacter(byte classId, byte race, byte alignment,
		byte sex, const Common::String &name, const byte stats[7]);
	void showCharacterCreation();
	void drawMenu2RosterList(uint bank, uint filter);
	void drawMenu2CharacterDetail(uint key, uint slot);
	void drawCharacterItemList(uint slot, uint firstItemOffset, uint firstChargeOffset,
		uint col);
	void drawMenu2SpellGrid(const byte *record);
	void showMenu2SpellGrid(const byte *record, bool inPlay);
	void showMenu2RenameCharacter(uint slot);
	void showMenu2DeleteCharacter(uint slot);
	void showMenu2ViewCharacters();
	bool loadCharactersFromFile(const Common::Path &path);
	bool saveMenu2Roster(bool syncParty = true);
	void showCharacterTransfer(const Formats::ImageResource &xfer);
	bool processMenu2TownHandoff(bool inGame = false, byte initialTown = 0);
	void resetMenu2Party();
	bool loadPlayMapLayers();
	uint16 pollPlayKeyboard();
	uint16 waitPlayKeyboard(uint16 count);
	uint16 getKeyInRangeOrEscape(byte first, byte last);
	bool isPlayKeyPending();
	void playPlaySoundEffect(int16 effect);
	struct QueuedSprite { int image, x, y; };
	Common::Array<QueuedSprite> _playSpriteQueue;
	Formats::ImageResource _playSky, _playFloor, _playWalls, _playAnimation, _playAutomap, _playTerrain;
	Formats::ImageResource _playOutdoorImages[3];
	const Formats::ImageFrame *_playFloorFrame = nullptr;
	byte _playMapType = 0;
	const byte *_playMapAttributes = nullptr;
	Formats::MonsterAnimationResource _playScriptMonster;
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

	bool loadIndoorResources(byte type);
	bool loadOutdoorTerrain();
	void drawPlayFrame(const Formats::ImageResource &resource, int image, int x, int y);
	void drawAutomapPanel();
	void drawOutdoorPanel();
	bool drawOutdoorScene();
	void redrawPlayView();
	void drawPlayDirection();
	bool beginEncounter();
	bool drawTrapFrame(uint16 frame, uint16 x, uint16 y);
	bool startCombatRound();
	bool animateMonsterInput(uint16 &key);
	void freeMonsterFrames();
	bool prepareMonsterAnimation(byte image);
	bool drawTerrainImage(byte image, byte frame);
	bool reloadPlayResources();
	bool finishEncounter();
	bool animatePlayInput(uint16 &key);
	bool processMapTransition(Formats::MapTransitionAction action, uint16 argument, uint32 &result);
	bool processBoundaryTransition(const Formats::MapBoundaryResult &boundary);
	void refreshPlayBoundary();
	bool syncControlRoster();
	bool selectInnParty(byte mode);
	bool showPartyLost();
	bool redrawPartyLost();
	bool advanceRest(int16 ticks);
	void refreshStatus();
	bool processPlaySearch();
	bool processPlayLoopAction(Formats::PlayLoopAction action, uint16 argument, uint16 &result);
	bool processPlayCommand(Formats::PlayCommandAction action, uint16 argument);
	bool resumeControlDeath();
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

	void queueEngineEvent(const Common::Event &event) {
		_engineEvents.push(event);
	}

	bool pollEngineEvent(Common::Event &event);
	void noteInputConsumed(const Common::Event &event);

	void sleepMillis(uint32 millis);

	void pumpViewEvents();

	void showIntro();
	void loadSpellMetadata();


	void applyResidentTable(const char *name);
	bool runMainMenu();
	bool runMenu2();
	void showPlayEntry();
	void drawCharacterFrame(byte color);
	void drawTextHorizontalBorder(uint left, uint right, uint row, byte color);
	void drawTextVerticalBorder(uint top, uint bottom, uint col, byte color);
	void drawPlayBorderJunctions();
	void drawPlayStatusSeparator();
	void drawPlayStatusSeparators();
	void drawPlayScreenFrame();
	void drawPlayPartyList();
	void drawPlayIndoorSidePanel();
	void drawPlayStatusBar();
	void drawCenteredPlayMessage(const char *text);
	uint16 readKeyWithAnimation();
	byte readKeyInRangeOrEscape(byte first, byte last);
	void handleTwoSlotPrompt(byte lastSlotKey, byte initialSlot, byte &firstSlot, byte &secondSlot);
	void openSpellTextWindow(const byte *record);
	void restoreSpellTextWindow();
	void writeConditionName(byte condition);
	void drawQuickReference();
	void showSpellCastError(byte index);
	void drawPressSpacePrompt();
	void drawEscToGoBackPrompt();
	void drawPlayDateAndFacing();
};

extern MM2Engine *g_engine;

} // namespace MM2
} // namespace MM

#endif

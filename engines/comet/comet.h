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

#ifndef COMET_H
#define COMET_H

#include "audio/mixer.h"
#include "common/array.h"
#include "common/config-manager.h"
#include "common/endian.h"
#include "common/events.h"
#include "common/file.h"
#include "common/hash-str.h"
#include "common/keyboard.h"
#include "common/list.h"
#include "common/random.h"
#include "common/savefile.h"
#include "common/scummsys.h"
#include "common/serializer.h"
#include "common/stream.h"
#include "common/system.h"
#include "common/textconsole.h"
#include "common/util.h"
#include "engines/engine.h"

#include "comet/console.h"
#include "comet/detection.h"
#include "comet/inventory.h"

namespace Comet {

class Dialog;
class Screen;

class Anim;
class MusicPlayer;
class CometEngine;
class CometConsole;

class Actor;
class Actors;
class AnimationResource;
class AnimationElement;
class AnimationCel;
struct AnimationFrame;
class AnimationManager;
class AnimationFrameList;
class InterpolatedAnimationElement;
class Input;
class Gui;
class ResourceManager;
class ScriptInterpreter;
class Scene;
class ScreenResource;
class SoundResource;
class TalkText;
class TextReader;
class TextResource;
class FontResource;
class SystemMouseCursor;

// The game's sound levels are 0 to 15, ScummVM's volumes 0 to 255
static const int kVolumeConversionFactor = 17;

enum {
	kDirectionUp		= 3,
	kDirectionLeft		= 2,
	kDirectionDown		= 1,
	kDirectionRight		= 4
};

enum {
	kCollisionNone		= 0,
	kCollisionBounds	= 1,
	kCollisionBoundsOff	= 2,
	kCollisionBlocking	= 3,
	kCollisionSceneExit	= 4,
	kCollisionSceneItem	= 5,
	kCollisionActor		= 6,
	kCollisionDisabled	= 8
};

enum {
	kActorPortrait	=	10
};

#define COLLISION(type, index) (((type) << 8) | (index))
#define COLLISION_TYPE(collision) (((collision) >> 8) & 0xFF)
#define COLLISION_INDEX(collision) ((collision) & 0xFF)

struct SpriteDraw {
	byte y;
	byte index;
};

struct GuiRectangle {
	int x, y, x2, y2, id;
};

struct Beam {
	int x1, y1, x2, y2;
};

typedef Common::Array<Common::Point> PointArray;

class Verbs {
public:
	Verbs() {
		clear();
	}
	void clear() {
		_look = false;
		_get = false;
		_talk = false;
	}
	bool isLookRequested() const { return _look; }
	bool isGetRequested() const { return _get; }
	bool isTalkRequested() const { return _talk; }
	void clearLookRequested() { _look = false; }
	void clearGetRequested() { _get = false; }
	void clearTalkRequested() { _talk = false; }
	void requestLook() { _look = true; }
	void requestGet() { _get = true; }
	void requestTalk() { _talk = true; }
protected:
	bool _look, _get, _talk;
};

class CometEngine : public Engine {
public:
	CometEngine(OSystem *syst, const CometGameDescription *gameDesc);
	~CometEngine() override;

	bool hasFeature(EngineFeature f) const override;
	void syncSoundSettings() override;

	uint32 getGameID() const;
	uint32 getFeatures() const;

	Common::Language getLanguage() const { return _language; }
	void setLanguage(Common::Language language);
	const Common::String& getTargetName() const { return _targetName; }
	bool isFloppy() const { return getFeatures() & GF_FLOPPY; }
	// The playable demo is the floppy game with its own start, banner and no saved games
	bool isDemo() const { return getFeatures() & GF_DEMO; }
	bool isEarlyDemo() const { return getFeatures() & GF_DEMO_EARLY; }
	// First letter of a language's text file in this version
	char textFileLetter(Common::Language language) const;

	Common::RandomSource *_rnd;

	Screen *_screen;
	Dialog *_dialog;
	Scene *_scene;
	AnimationManager *_animationMan;
	ResourceManager *_res;
	Input *_input;
	TalkText *_talkText;

	TextReader *_textReader;
	TextResource *_globalStrings, *_inventoryItemNames;

	Gui *_gui;

	int16 _animationType;

	Actors *_actors;

	byte _paletteBrightness, _paletteRedness;
	bool _clearScreenRequest;

	int _backgroundFileIndex;

	// 0..15, as on the options screen
	int _gameSpeed;

	bool _loadgameRequested;
	int16 _moduleNumber, _sceneNumber;

	AnimationResource *_inventoryItemSprites, *_iconSprite;
	const byte *_currCursorSprite;

	byte *_screenPalette;

	byte *_gamePalette;

	int _gameLoopCounter;
	bool _endIntroLoop;

	int _textColorFlag;
	bool _itemInSight;

	int16 _scriptRandomValue;

	Verbs _verbs;
	Inventory _inventory;

	// Audio
	MusicPlayer *_music;

	// Filenames
	Common::String _animPakName;

	Audio::SoundHandle _sampleHandle;
	SoundResource *_soundResource;
	int _currSoundResourceIndex;

	void syncUpdate(bool screenUpdate = true);

	void useCurrentInventoryItem();
	void enqueueActorForDrawing(int y, int actorIndex);

	AnimationFrame *getAnimationFrame(int animationSlot, int animIndex, int animFrameIndex);

	// cursorSprite = NULL uses the engine's system cursor
	void setMouseCursor(int cursorNum);
	void setMouseCursorSprite(const AnimationCel *cursorSprite);

	int16 randomValue(int maxValue);

	void drawBubble(int x1, int y1, int x2, int y2);
	void beep();
	void exitGame();

	// Scene
	void initSceneBackground(bool loadingGame = false);

	int handleSceneExitCollision(int sceneExitIndex);

	void drawLineOfSight();

	AnimationResource *getGlobalAnimationResource(int16 animationType);

	// Misc
	int comparePointXY(int x, int y, int x2, int y2);

	// Script
	int16 *_systemVars[256];
	int16 _scriptVars[256];

	bool rectCompare(const Common::Rect &rect1, const Common::Rect &rect2);

	int findRect(const GuiRectangle *rects, int x, int y, int count, int defaultId);
	void warpMouseToRect(const GuiRectangle &rect);
	void warpMouseTo(int x, int y);

	bool isActorNearActor(int actorIndex1, int actorIndex2, int x, int y);
	bool isPlayerInZone(int x1, int y1, int x2, int y2);

	// Save/load
	// Saving and loading are blocked inside a screen or wait with a loop of its own, where the original cannot open its menu.
	bool _saveBlocked = false;
	// Set while the game's own menu shows the ScummVM save or load dialog
	bool _inGameMenuDialog = false;
	bool canLoadGameStateCurrently(Common::U32String *msg = nullptr) override;
	bool canSaveGameStateCurrently(Common::U32String *msg = nullptr) override;
	Common::Error loadGameStream(Common::SeekableReadStream *stream) override;
	Common::Error saveGameStream(Common::WriteStream *stream, bool isAutosave = false) override;
	// The last slot, so that it is not one of the rows of the game's own save screens
	static const int kAutosaveSlot = 999;
	int getAutosaveSlot() const override { return kAutosaveSlot; }
	void createSaveThumbnail(Graphics::Surface &thumb);

	void syncAsPoint(Common::Serializer &s, Common::Point &point);
	void syncAsRect(Common::Serializer &s, Common::Rect &rect);

	int handleMap();

	void playMusic(int musicNumber);
	void playSample(int sampleNumber, int loopCount);

	void playCutscene(int fileIndex, int frameListIndex, int backgroundIndex, int loopCount, int soundFramesCount, byte *soundFramesData);

	// Unused in Comet CD
	//byte _beamColor;
	//int _beamColorIncr;

	void addBeam(int x1, int y1, int x2, int y2);
	void delayMillis(int ms);

	// Misc
	int calcDirection(int fromX, int fromY, int toX, int toY);

protected:
	Common::Error run() override;
	// The letter of a language's text file (T French, E English, S Spanish, D German, I Italian)
	static char languageLetter(Common::Language language);

	const CometGameDescription *_gameDescription;
	ScriptInterpreter *_script;

	ScreenResource *_sceneBackgroundResource;

	byte *_tempScreen;
	Common::Language _language;
	AnimationCel *_mouseCursors[7];

	int _itemX, _itemY, _itemDirection;

	int _paletteStatus;

	// When the next game tick or cut-scene frame is due, and the start of the retrace clock (milliseconds)
	uint32 _nextTickMillis;
	uint32 _retraceBase;

	int16 _startupModuleNumber, _startupSceneNumber;
	int16 _currentModuleNumber, _currentSceneNumber;
	int16 _prevModuleNumber, _prevSceneNumber;

	AnimationResource *_bubbleSprite, *_heroSprite, *_cursorSprite;
	AnimationResource *_sceneDecorationSprite;
	SystemMouseCursor *_systemMouseCursor;

	byte *_backupPalette;

	byte *_flashbakPal;
	byte *_introPalette1, *_introPalette2;

	// Sprite array
	Common::Array<SpriteDraw> _spriteDrawQueue;

	// Filenames
	Common::String _scenePakName, _scriptFileName;

	void initAndLoadGlobalData();
	void loadGlobalTextData();
	void initData();

	bool isKeyInputEnabled();
	void handleKeyInput();
	bool isTickDue(uint32 millis);
	void presentAndSleep(uint32 dueMillis);
	void waitForCutsceneFrame();

	void drawTextIllsmouth();
	// Script variable 1000 of the demo: 0 while the slide show runs, 1 while playing
	bool isDemoPlaying() const { return _scriptVars[0] != 0; }
	void drawDemoBanner();
	void checkCurrentInventoryItem();

	void setModuleAndScene(int moduleNumber, int sceneNumber);
	void updateWalkToDirection(int walkDirection);
	void updateGame();
	void updateModuleNumber();
	void updateSceneNumber();
	void getItemInSight();
	void lookAtItemInSight(bool showText);
	void buildSpriteDrawQueue();
	void addToSpriteDrawQueue(int y, int actorIndex, int insertIndex);
	void enqueueSceneDecorationForDrawing();
	void updateHeroLife();
	void resetVars();

	void drawSpriteQueue();
	void drawActor(int actorIndex);

	void freeAnimationsAndSceneDecoration();

	void updateScreen();
	void updateMouseCursor();
	int _beepCount;

	// Scene
	void loadSceneBackground();
	void loadSceneDecoration();
	void drawSceneDecoration();
	int handleLeftRightSceneExitCollision(int newModuleNumber, int newSceneNumber);

	void handleSceneChange(int sceneNumber, int moduleNumber);

	// Script
	void loadAndRunScript(bool loadingGame = false);
	void restartGame();
	bool importOriginalSave(Common::SeekableReadStream &in);
	void finishLoadedState();
	void runLoadScreenRequest();

	void syncScriptVars(Common::Serializer &s);
	void syncModuleSceneInfo(Common::Serializer &s);
	void syncPaletteInfo(Common::Serializer &s);
	void sync(Common::Serializer &s);

	// Beams
	Common::Array<Beam> _beams;
	void drawBeam(int x1, int y1, int x2, int y2);
	void drawBeams();

	void initSystemVars();

	void introMainLoop();
	void cometMainLoop();
	void museumMainLoop();
	void checkPauseGame();
};

} // End of namespace Comet

#endif

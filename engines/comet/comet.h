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

#include "common/scummsys.h"
#include "common/endian.h"
#include "common/array.h"
#include "common/list.h"
#include "common/file.h"
#include "common/stream.h"
#include "common/util.h"
#include "common/random.h"
#include "common/savefile.h"
#include "common/serializer.h"
#include "common/system.h"
#include "common/textconsole.h"
#include "common/hash-str.h"
#include "common/events.h"
#include "common/keyboard.h"
#include "common/config-manager.h"
#include "audio/mixer.h"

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
protected:
	Common::Error run() override;
	void shutdown();

	bool initGame();

public:
	CometEngine(OSystem *syst, const CometGameDescription *gameDesc);
	~CometEngine() override;

	bool hasFeature(EngineFeature f) const override;
	void syncSoundSettings() override;

	uint32 getGameID() const;
	uint32 getFeatures() const;

	Common::Language getLanguage() const { return _language; }
	void setLanguage(Common::Language language);
	// The letter of a language's text file (T French, E English, S Spanish, D German, I Italian)
	static char languageLetter(Common::Language language);
	const Common::String& getTargetName() const { return _targetName; }
	bool isFloppy() const { return getFeatures() & GF_FLOPPY; }
	// The playable demo is the floppy game with its own start, banner and no saved games
	bool isDemo() const { return getFeatures() & GF_DEMO; }
	bool isEarlyDemo() const { return getFeatures() & GF_DEMO_EARLY; }
	// First letter of a language's text file in this version
	char textFileLetter(Common::Language language) const;

	const char *getGameFile(int fileType);

	const CometGameDescription *_gameDescription;

private:
	bool detectGame();

//protected:
// Everything is public during the transition phase to more object-oriented design
public:
	Common::RandomSource *_rnd;

	Screen *_screen;
	Dialog *_dialog;
	ScriptInterpreter *_script;
	Scene *_scene;
	AnimationManager *_animationMan;
	ResourceManager *_res;
	Input *_input;

	ScreenResource *_sceneBackgroundResource;
	TalkText *_talkText;

	byte *_tempScreen;

	TextReader *_textReader;
	Common::Language _language;
	TextResource *_globalStrings, *_inventoryItemNames;

	Gui *_gui;
	AnimationCel *_mouseCursors[7];

	int16 _animationType;

	Actors *_actors;

	int _itemX, _itemY, _itemDirection;

	int _paletteStatus;
	byte _paletteBrightness, _paletteRedness;
	bool _clearScreenRequest;

	int _backgroundFileIndex;

	// 0..15, as on the options screen
	int _gameSpeed;
	// When the next game tick or cut-scene frame is due, and the start of the retrace clock (milliseconds)
	uint32 _nextTickMillis;
	uint32 _retraceBase;

	bool _loadgameRequested;

	int16 _startupModuleNumber, _startupSceneNumber;
	int16 _moduleNumber, _sceneNumber;
	int16 _currentModuleNumber, _currentSceneNumber;
	int16 _prevModuleNumber, _prevSceneNumber;

	AnimationResource *_bubbleSprite, *_heroSprite, *_inventoryItemSprites, *_cursorSprite, *_iconSprite;
	AnimationResource *_sceneDecorationSprite;
	const byte *_currCursorSprite;
	SystemMouseCursor *_systemMouseCursor;

	byte *_screenPalette, *_backupPalette;

	byte *_gamePalette, *_flashbakPal;
	byte *_introPalette1, *_introPalette2;

	int _gameLoopCounter;
	bool _endIntroLoop;

	int _textColorFlag;
	bool _itemInSight;

	int _portraitTalkCounter, _portraitTalkAnimNumber;

	int16 _scriptRandomValue;

	Verbs _verbs;
	Inventory _inventory;

	// Audio
	MusicPlayer *_music;

	// Sprite array
	Common::Array<SpriteDraw> _spriteDrawQueue;

	// Filenames
	Common::String _animPakName, _scenePakName, _scriptFileName;

	Audio::SoundHandle _sampleHandle;
	SoundResource *_soundResource;
	int _currSoundResourceIndex;

	void initAndLoadGlobalData();
	void loadGlobalTextData();
	void initData();

	bool isKeyInputEnabled();
	void handleKeyInput();
	void syncUpdate(bool screenUpdate = true);
	bool isTickDue(uint32 millis);
	void waitForCutsceneFrame();

	void drawTextIllsmouth();
	// Script variable 1000 of the demo: 0 while the slide show runs, 1 while playing
	bool isDemoPlaying() const { return _scriptVars[0] != 0; }
	void drawDemoBanner();

	void useCurrentInventoryItem();
	void checkCurrentInventoryItem();

	void stopText();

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
	void enqueueActorForDrawing(int y, int actorIndex);
	void updateHeroLife();
	void handleActorCollision(int actorIndex, Actor *actor, Common::Rect &obstacleRect);
	void actorMoveAroundObstacle(int actorIndex, Actor *actor, Common::Rect &obstacleRect);
	void resetVars();

	void drawSpriteQueue();
	void drawActor(int actorIndex);

	void updateTextDialog();
	void updateText();
	void updateTalkAnims();
	void updatePortraitAnimation(Actor *actor);
	void updateActorAnimation(Actor *actor);
	void actorUpdateWalking(Actor *actor, int actorIndex, bool skipCollision, Common::Rect &obstacleRect);
	bool updateActorPosition(int actorIndex, Common::Rect &obstacleRect);
	void freeAnimationsAndSceneDecoration();

	int getPortraitTalkAnimNumber();
	AnimationFrame *getAnimationFrame(int animationSlot, int animIndex, int animFrameIndex);

	void updateScreen();

	// cursorSprite = NULL uses the engine's system cursor
	void setMouseCursor(int cursorNum);
	void setMouseCursorSprite(const AnimationCel *cursorSprite);
	void updateMouseCursor();

	int16 randomValue(int maxValue);

	void drawBubble(int x1, int y1, int x2, int y2);
	void beep();
	void exitGame();
	int _beepCount;
	void setText(byte *text);
	void resetTextValues();
	void drawDialogTextBubbles();
	void showTextBubble(int index, byte *text, int textDuration);

	// Scene
	void initSceneBackground(bool loadingGame = false);
	void initSceneDecorationBlockingRects();
	void loadSceneBackground();
	void loadSceneDecoration();
	void drawSceneDecoration();

	int handleSceneExitCollision(int sceneExitIndex);
	int handleLeftRightSceneExitCollision(int newModuleNumber, int newSceneNumber);

	void handleSceneChange(int sceneNumber, int moduleNumber);

	void drawLineOfSight();

	void moveActorAroundBounds(int index, Actor *actor);

	void blockInput(int flagIndex);
	void unblockInput();

	int mouseCalcCursorDirection(int fromX, int fromY, int toX, int toY);

	// Marche
	bool isAnimationSlotUsed(int16 animationSlot);
	void clearAnimationSlotByIndex(int16 animationSlot);
	AnimationResource *getGlobalAnimationResource(int16 animationType);
	void unloadActorSprite(Actor *actor);

	// Actor
	void actorInit(int itemIndex, int16 animationSlot);
	void actorSetDirection(Actor *actor, int direction);
	void actorSetDirectionAdd(Actor *actor, int directionAdd);
	void actorSetAnimNumber(Actor *actor, int index);
	void actorStopWalking(Actor *actor);
	void actorCalcDirection(Actor *actor);
	void actorGetNextWalkDestXY(Actor *actor, int &x, int &y);
	void actorSetPosition(int index, int x, int y);
	void actorUpdateLife(Actor *actor, int flag);
	void actorSaveWalkDestXY(Actor *actor);
	bool actorStartWalking(int actorIndex, int x, int y);
	Actor *getActor(int index);

	// Misc
	int comparePointXY(int x, int y, int x2, int y2);

	// Script
	int16 *_systemVars[256];
	int16 _scriptVars[256];
	void loadAndRunScript(bool loadingGame = false);

	bool rectCompare(const Common::Rect &rect1, const Common::Rect &rect2);

	int findRect(const GuiRectangle *rects, int x, int y, int count, int defaultId);
	void warpMouseToRect(const GuiRectangle &rect);
	void warpMouseTo(int x, int y);

	bool isActorNearActor(int actorIndex1, int actorIndex2, int x, int y);
	bool isPlayerInZone(int x1, int y1, int x2, int y2);

	// Save/load

	bool _isSaveAllowed;
	// Saving and loading are blocked inside a screen or wait with a loop of its own, where the original cannot open its menu.
	bool _saveBlocked = false;
	// Set while the game's own menu shows the ScummVM save or load dialog
	bool _inGameMenuDialog = false;
	bool canLoadGameStateCurrently(Common::U32String *msg = nullptr) override;
	bool canSaveGameStateCurrently(Common::U32String *msg = nullptr) override;
	Common::Error loadGameState(int slot) override;
	Common::Error saveGameState(int slot, const Common::String &description, bool isAutosave = false) override;
	Common::Error loadGameStream(Common::SeekableReadStream *stream) override;
	Common::Error saveGameStream(Common::WriteStream *stream, bool isAutosave = false) override;
	// The last slot, so that it is not one of the rows of the game's own save screens
	static const int kAutosaveSlot = 999;
	int getAutosaveSlot() const override { return kAutosaveSlot; }
	bool savegame(const char *filename, const char *description, bool isAutosave = false);
	void createSaveThumbnail(Graphics::Surface &thumb);
	bool loadgame(const char *filename);
	void restartGame();
	bool importOriginalSave(Common::SeekableReadStream &in);
	void finishLoadedState();
	void runLoadScreenRequest();
	const char *getSavegameFilename(int num);
	static Common::String getSavegameFilename(const Common::String &target, int num);

	void syncAsPoint(Common::Serializer &s, Common::Point &point);
	void syncAsRect(Common::Serializer &s, Common::Rect &rect);

	void syncScriptVars(Common::Serializer &s);
	void syncModuleSceneInfo(Common::Serializer &s);
	void syncPaletteInfo(Common::Serializer &s);
	void sync(Common::Serializer &s);

	int handleMap();

	void playMusic(int musicNumber);
	void playSample(int sampleNumber, int loopCount);

	void playCutscene(int fileIndex, int frameListIndex, int backgroundIndex, int loopCount, int soundFramesCount, byte *soundFramesData);

	// Beams
	Common::Array<Beam> _beams;

	// Unused in Comet CD
	//byte _beamColor;
	//int _beamColorIncr;

	void addBeam(int x1, int y1, int x2, int y2);
	void drawBeam(int x1, int y1, int x2, int y2);
	void drawBeams();

	void initSystemVars();

	void introMainLoop();
	void cometMainLoop();
	void museumMainLoop();
	void checkPauseGame();
	void delayMillis(int ms);

public:
	// Misc
	int calcDirection(int fromX, int fromY, int toX, int toY);
	void drawSceneExits();

protected:

private:
	CometConsole *_console;
};

void plotProc(int x, int y, int color, void *data = NULL);

} // End of namespace Comet

#endif

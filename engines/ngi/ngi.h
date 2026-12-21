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

#ifndef NGI_FULLPIPE_H
#define NGI_FULLPIPE_H

#include "audio/mixer.h"
#include "common/scummsys.h"
#include "common/events.h"
#include "common/hash-str.h"
#include "common/keyboard.h"
#include "common/ptr.h"
#include "common/random.h"
#include "common/savefile.h"
#include "common/system.h"
#include "graphics/managed_surface.h"

#include "engines/engine.h"
#include "ngi/detection.h"
#include "ngi/console.h"
#include "ngi/debugchannels.h"
#include "ngi/fader.h"
#include "ngi/gamemodule.h"
#include "ngi/gobject.h"
#include "ngi/render.h"
#include "ngi/savefiles.h"
#include "ngi/soundmanager.h"

namespace Audio {
class SoundHandle;
}

namespace Common {
class Archive;
class Serializer;
}

namespace NGI {

struct XmlCheck;

namespace Fullpipe {
class Lift;
class FlyPack;
class TaskManager;
class TutorialManager;
class HintManager;
class Help;
class NoActionLogger;
class AchievementsManager;
class ObjHelperManager;
class ObjHelperHint;
class ExitManager;
class Tremble;
class Map;
class Settings;
class ArcadeInterface;
class CatalogManager;
class ChapterManager;
class StateManager;
class Notebook;
class SplashScreen;
class WaitScreen;
class Vars;
} // End of namespace Fullpipe

enum NGIActions {
	kActionNone,
	kActionPause,
	kActionStopSounds,
	kActionToggleMute,
	kActionMapOpen,
	kActionMapClose,
	kActionHelp,
	kActionInventory,
	kActionSkipIntro,
	kActionSkipCredits,
	kActionCloseDialog,
};

#define MAXGAMEOBJH 10000

struct NGIGameDescription;


class BehaviorController;
class BaseModalObject;
class GameLoader;
class RenderResources;
class GameVar;
class CursorController;
class Inventory2;
class Inventory;
class GuiManager;
class Cursor;
struct Entrance;
class Command;
class PreloadManager;
class SaveExtension;
class PhysMaterials;
class PhysRegistrator;
class DialogController;
class MoviePlayer;
class MessageQueueBuilder;
class Debugger;
class BitmapFont;
class TextContainer;
class XmlNode;
class GameProject;
class VisibleObject;
class GlobalMessageQueueList;
struct MessageHandler;
class MessageQueue;
class AniHandler;
class NGIArchive;
class PictureObject;
class SceneTag;
struct WinPreloadItem;
class Scene;
class Sound;
class SoundList;
class AniObject;
typedef Common::Array<int16> MovTable;
typedef Common::Array<Common::Point> PointList;

struct Palette {
	uint32 pal[256];
	uint size;

	Palette() {
		size = 0;
		memset(pal, 0, 256 * 4);
	}

	void copy(const Palette &src) {
		size = src.size;
		memcpy(pal, src.pal, 256 * 4);
	}
};

typedef Common::HashMap<uint16, Common::String> GameObjHMap;

int global_messageHandler1(Command *cmd);
int global_messageHandler2(Command *cmd);
int global_messageHandler3(Command *cmd);
int global_messageHandler4(Command *cmd);
void global_messageHandler_handleSound(Command *cmd);


/** Pixels beyond each side of the 800x600 area on a 16:9 screen (CRender::AdjustSize) */
enum {
	kWideMargin = 133
};

/** The AKeyEvent_getKeyCode value of a desktop key (0: unused); GUI and controllers get these */
uint32 androidKeyCode(Common::KeyCode key);

class NGIEngine : public ::Engine, public GObject, public RenderableObject {
protected:

	Common::Error run() override;
	Common::Error initGame();
	/** The start of the XML project, in the order of CGame::Create (see run) */
	bool splashWanted() const;
	Common::Error initScreen(int width, int height);
	void setupXmlKeymaps();

public:
	NGIEngine(OSystem *syst, const NGIGameDescription *gameDesc);
	~NGIEngine() override;

	void initialize();
	void restartGame();
	bool shouldQuit();

	void setMusicAllowed(int val) { _musicAllowed = val; }

	// Detection related functions
	const NGIGameDescription *_gameDescription;
	// Engine revision of the build as YYYYMM, compared in code that differs between builds
	// (200502 popovich, 201509 Full Pipe 2015 Android; NGI_PROJECT_NOTES.md)
	const uint32 _gameVersion;
	const EngineLine _engineLine;
	/** g_scrollOffsetX/Y (4859A8/AC of 200408): scroll offset of the click, always 0 */
	int _clickScrollX = 0;
	int _clickScrollY = 0;
	// The Android XML project of 2015 (Windows XML games from 200502 on use usesEngine2005)
	bool usesXMLProject() const { return _gameVersion >= 201501; }
	// The 1997 Windows engine (mdream, 1999, 2004): 8 bit virtual screen, the oldest formats
	bool usesEngine1997() const { return _gameVersion == 199705 || _gameVersion == 199907 || _gameVersion == 200404; }
	// The 2000 Windows engine (New Barmaley, Barmaley Returns, Halge, AniGames): 1997 project, NL libs
	bool usesEngine2000() const {
		return _gameVersion == 200008 || _gameVersion == 200010 || _gameVersion == 200103 || _gameVersion == 200110 || _gameVersion == 200212;
	}
	// The 2002 revision of the Barmaley core (AniGames): where it differs from Halge
	bool usesEngine2002() const { return _gameVersion == 200212; }
	// The 2004 Windows engine (pilot7): the Windows path with the changes of 200408
	bool usesEngine2004() const { return _gameVersion >= 200408 && _gameVersion < 201501; }
	// The 2005 Windows engine (popovich, later XML games): the Windows path with the 200502 changes
	bool usesEngine2005() const { return _gameVersion >= 200502 && _gameVersion < 201501; }
	// The 2006 Windows engine (lostpilots, later classic XML games): the 200601 changes on top of 2005
	bool usesEngine2006() const { return _gameVersion >= 200601 && _gameVersion < 201501; }
	// The 8 bit virtual screen of Ngi32 (1997 builds), pictures are copied with the palette indices
	bool usesScreen8() const { return _gameVersion == 199705 || _gameVersion == 199907 || _gameVersion == 200404; }
	// The 16 bit virtual screen of Ngi32 (ngiTuneDirectDraw 0x1004 pilot7, 0x2004 AniGames), RGB565
	bool usesScreen16() const { return _gameVersion == 200408 || _gameVersion == 200212; }
	// Full Pipe scene logic only (fullpipe/*.cpp); common code compares _gameVersion instead
	bool isAndroidFullPipe() const;
	uint32 getFeatures() const;
	bool isDemo();
	/** onInputEvent (E833C): the event of the window of the XML project */
	bool handleGuiEvent(const Common::Event &event);
	Common::Language getLanguage() const;
	const char *getResourceLocale() const;
	/** The data has the resources of the language (data/res_<locale>) */
	bool hasResourceLocale(const Common::String &locale) const;
	/** Switches the language of the game (D6514 - D6516) */
	void setResourceLocale(const Common::String &locale);
	/** The text of the language before the last switch as it is in the language now (D6516) */
	Common::String retranslate(const Common::String &text) const { return _retranslation.getValOrDefault(text, text); }
	/** The managers and GUI elements that keep texts take the ones of the new language */
	void relocalizeTexts();
	/** CSingleton<CArcadeInterface>::GetInst: created when first needed */
	Fullpipe::ArcadeInterface &arcadeInterface();
	/** CSingleton<CDialogController>::GetInst: created when first needed */
	DialogController &dialogController();
	/** CSingleton<CMoviePlayer>::GetInst (FC69C): created when first needed */
	MoviePlayer &moviePlayer();
	/** CSingleton<CMessageQueueBuilder>::GetInst (191AC8): created when first needed */
	MessageQueueBuilder &messageQueueBuilder();
	/** CSingleton<CDebugger>::GetInst (FC990): created when first needed */
	Debugger &debugger();
	/** CTextContainer::Load of the game language */
	void loadTexts();
	/** CTextContainer::GetText: the string of the game language (the id when there is none) */
	Common::String getText(const Common::String &id);
	/** CTextContainer::GetTextNode (1255D8): the TEXT node of the id, none for an unknown id */
	const XmlNode *getTextNode(const Common::String &id);
	/** CFontController::GetFont: the font file of res_<locale>/Fonts, loaded once; null on failure */
	BitmapFont *getFont(const Common::String &name);
	uint loadFonts();
	Common::Platform getPlatform() const;
	const char *getGameId() const;
	int getGameGID() const;
	const char *getGameFile() const;

	Common::RandomSource _rnd;

	Common::KeyCode _keyState;
	uint16 _buttonState;

	bool updateEvents();

	Graphics::ManagedSurface _backgroundSurface;
	Render _render;
	// CRender +24 in surface pixels, 0 at 800x600
	int _wideOfs = 0;
	int gameWidth() const { return _render._width; }
	int gameHeight() const { return _render._height; }
	void initRender(int width, int height);

	/** CRender +156: declared first, so it is destroyed after everything that holds a texture */
	Common::ScopedPtr<RenderResources> _renderResources;
	Common::ScopedPtr<GameLoader> _gameLoader;
	GameProject *_gameProject;
	bool loadGam(const char *fname, int scene = 0);

	void loadGameObjH();
	Common::String gameIdToStr(uint16 id);

	GameVar *getGameLoaderGameVar();
	CursorController *getGameLoaderInputController();

	int _gameProjectVersion;
	int _pictureScale;
	int _scrollSpeed;
	bool _updateFlag;
	bool _flgCanOpenMap;
	bool _gamePaused;
	bool _flgGameIsRunning;
	bool _inputArFlag;
	bool _recordEvents;
	bool _mainMenu_debugEnabled;

	Common::Rect _sceneRect;
	int _sceneWidth;
	int _sceneHeight;
	Scene *_currentScene;
	Scene *_loaderScene;
	Scene *_scene2;
	Scene *_scene3;
	AniObject *_aniMan;
	AniObject *_aniMan2;
	Palette _defaultPalette;
	const Palette *_globalPalette;

	CursorController *_inputController;
	bool _inputDisabled;

	int _currentCheat;
	int _currentCheatPos;

	void defHandleKeyDown(int key);

	SoundList *_currSoundList1[11];
	int _currSoundListCount;
	bool _soundEnabled;
	bool _flgSoundList;
	Common::Path _sceneTracks[10];
	int _numSceneTracks;
	bool _sceneTrackHasSequence;
	int _musicMinDelay;
	int _musicMaxDelay;
	int _musicLocal;
	Common::String _trackName;
	int _trackStartDelay;
	Common::Path _sceneTracksCurrentTrack;
	bool _sceneTrackIsPlaying;

	void stopAllSounds(int flags = -1);
	void toggleMute();
	Sound *findSound(int id) const;
	void playSound(int id, int flag, int creator = 0, float volume = -1, float pan = -1);
	// CSettings::GetSound/GetMusic/SetSound/SetMusic: 0..100 (CGame +20, +24 in the original)
	int getSoundSetting();
	int getMusicSetting();
	void setSoundSetting(int volume);
	void setMusicSetting(int volume);
	void syncSoundSettings() override;
	void playTrack(GameVar *sceneVar, const char *name, bool delayed);
	int getSceneTrack();
	void updateTrackDelay();
	void startSceneTrack();
	void startSoundStream1(const Common::Path &trackName);
	void playOggSound(const Common::Path &trackName, Audio::SoundHandle &stream);
	void stopSoundStream2();
	void stopAllSoundStreams();
	void stopAllSoundInstances(int id);
	void updateSoundVolume();
	void setMusicVolume(int vol);

	int _sfxVolume;
	int _musicVolume;

	Common::ScopedPtr<GlobalMessageQueueList> _globalMessageQueueList;
	MessageHandler *_messageHandlers;

	int _msgX;
	int _msgY;
	int _msgObjectId2;
	int _msgId;

	Common::List<Command *> _exCommandList;
	bool _isProcessingMessages;

	int _mouseVirtX;
	int _mouseVirtY;
	Common::Point _mouseScreenPos;
	bool _touchDown = false; // Android: the left button is down (the touch)

	Common::ScopedPtr<BehaviorController> _behaviorManager;

	Common::ScopedPtr<MovTable> _movTable;

	Common::ScopedPtr<Fullpipe::FlyPack> _floaters;
	// 2015 revision (CSingleton<CTaskManager>, CSingleton<CChapterManager>); null in older builds
	Common::ScopedPtr<Fullpipe::TaskManager> _taskManager;
	/** CSingleton<CTutorialManager>: the tutorials of tutorials.xml (Android) */
	Common::ScopedPtr<Fullpipe::TutorialManager> _tutorialManager;
	/** CSingleton<CHintManager> (hints.xml), <CHelp> (help.xml), <CNoActionLogger> */
	Common::ScopedPtr<Fullpipe::HintManager> _hintManager;
	Common::ScopedPtr<Fullpipe::Help> _help;
	Common::ScopedPtr<Fullpipe::NoActionLogger> _noActionLogger;
	/** CSingleton<CObjHelperManager> (objhelpers.xml), CSingleton<CObjHelperHint> (objhints.xml) */
	Common::ScopedPtr<Fullpipe::ObjHelperManager> _objHelperManager;
	Common::ScopedPtr<Fullpipe::ObjHelperHint> _objHelperHint;
	/** CSingleton<CPreloadManager>: the loading and freeing of the textures of the scenes (Android) */
	Common::ScopedPtr<PreloadManager> _preloadManager;
	/** CSingleton<CExitManager>: the exits of the scenes (Android) */
	Common::ScopedPtr<Fullpipe::ExitManager> _exitManager;
	Common::ScopedPtr<Fullpipe::Tremble> _tremble;
	/** CSingleton<CMap>: the state of the map of the game (Android) */
	Common::ScopedPtr<Fullpipe::Map> _map;
	Common::ScopedPtr<Fullpipe::ArcadeInterface> _arcadeInterface;
	Common::ScopedPtr<DialogController> _dialogController;
	Common::ScopedPtr<MoviePlayer> _moviePlayer;
	Common::ScopedPtr<MessageQueueBuilder> _messageQueueBuilder;
	Common::ScopedPtr<Debugger> _debugger;
	Common::ScopedPtr<Fullpipe::ChapterManager> _chapterManager;
	/** CSingleton<CStateManager>: objstates.xml (201501 and later), null in older builds */
	Common::ScopedPtr<Fullpipe::StateManager> _stateManager;
	/** CSingleton<CAchievementsManager>: the achievements and their banners (achievements.xml) */
	Common::ScopedPtr<Fullpipe::AchievementsManager> _achievementsManager;
	/** CSingleton<CCatalogManager>: the characters of catalog.xml (Android) */
	Common::ScopedPtr<Fullpipe::CatalogManager> _catalogManager;
	/** CGame +112, made when first asked for (Android) */
	Common::ScopedPtr<Fullpipe::Settings> _settings;
	/** What differs from game to game (the scene switch, saving) */
	Common::ScopedPtr<GameModule> _game;
	Fullpipe::Settings &settings();
	/** The files of the Saves folder (PP_App), in memory (D120) */
	SaveFiles _saveFiles;
	SaveFiles &saveFiles() { return _saveFiles; }
	/** CSingleton<CPhysMaterials>, <CPhysRegistrator>: made when first asked for */
	Common::ScopedPtr<PhysMaterials> _physMaterials;
	Common::ScopedPtr<PhysRegistrator> _physRegistrator;
	PhysMaterials &physMaterials();
	PhysRegistrator &physRegistrator();
	Common::ScopedPtr<AniHandler> _aniHandler;

	Common::Array<Common::Point> _arcadeKeys;

	void deleteModalObject();
	void dismissOverlaysForLoad();
	void endTutorialsAfterLoad();

	void initMap();
	void updateMap(WinPreloadItem *pre);
	void updateMapPiece(int mapId, int update);
	void drawFrame(byte brightness);
	/** CGame::Render (FC56C) */
	void renderObject() override;
	byte _frameBrightness = 255; // of the scene change fade
	Common::Error updateScreen(uint32 elapsed, byte &brightness, bool redraw);

	void freeGameLoader();
	void cleanup();
	/** CGame::OnHide (FC16C): the scenes of the stack are hidden and the stack is emptied */
	void onHide();
	/** CGame::Destroy (FD124): the exit of the 2015 game */
	void destroyGame();

	bool _gameContinue;
	bool _needRestart;
	bool _flgPlayIntro;
	int _musicAllowed;
	bool _normalSpeed;

	void enableSaves() { _isSaveAllowed = true; }
	void disableSaves(Command *ex);
	bool isSaveAllowed();

	void initObjectStates();
	void setLevelStates();
	void setSwallowedEggsState();
	void loadAllScenes();

	void initCursors();
	void addCursor(Cursor *cursorInfo, Scene *inv, int pictureId, int ofsX, int ofsY, int itemPictureOffsX, int itemPictureOffsY);

	int32 _mapTable[200];

	Scene *_inventoryScene;
	Inventory2 *_inventory2;
	/** CGame +116: the Android inventory (scene 0 made by inventory.xml), 0 if create_inv is off */
	Inventory *_inventory = nullptr;
	/** CGame +120: the wait screen (sc_waitscreen.xml, scene 1), made by CreateContent; owned */
	Common::ScopedPtr<Fullpipe::WaitScreen> _waitScreen;
	bool _gameRunning = false; // CGame +100 (set by Run FC19E, cleared by Destroy FD124)
	bool _renderLock = false; // CGame +101 (CGame::Update FE5C4 and the wait and splash renders)
	/** CGame +124: the splash scene (CGame::CreateSplashScreen) while the game starts, 0 afterwards */
	Common::ScopedPtr<Fullpipe::SplashScreen> _splashScreen;
	/** CGame::IncrementLoadingPercent (FC288): MSG_INC_LOAD_PERCENT to the splash, if any */
	void incrementLoadingPercent(int count);
	/** The settings and the start of the XML project (CSplashScreenController::StartGame) */
	void initXmlSettings();
	Common::Error startXmlGame();
	int _currSelectedInventoryItemId;

	int32 _updateTicks;
	int32 _lastInputTicks;
	int32 _lastButtonUpTicks;

	BaseModalObject *_modalObject;
	/** CFader (CSingleton<CFader> in the original) */
	Fader _fader;
	/** CSoundManager: the sounds of all the scenes (they register themselves) */
	SoundManager _soundManager;

	int (*_updateScreenCallback)();
	int (*_updateCursorCallback)();

	void drawAlphaRectangle(int x1, int y1, int x2, int y2, int alpha);
	/** copyRectToScreen of the virtual screen, converted to the host format (popovich: 32 bit) */
	void presentRect(int x, int y, int width, int height);
	void sceneFade(Scene *sc, bool direction);

	int _cursorId;
	int _minCursorId;
	int _maxCursorId;
	Common::Array<int> _objectIdCursors;
	VisibleObject *_objectAtCursor;
	int _objectIdAtCursor;

	void setCursor(int id);
	void updateCursorCommon();

	int getStateId(const Common::String &objname);
	void setState(const Common::String &name, int state);
	/** CStateManager::SetState(name, name) (1A013E) */
	void setState(const Common::String &name, const Common::String &stateTitle);
	int getStateValue(const Common::String &name, const char *state);
	/** CStateManager::GetState: the title of the state of the object (empty when it is in none) */
	Common::String getState(const Common::String &name);

	void sceneAutoScrolling();
	// XML projects: the per-frame update of the scene logic
	void updateSceneLogic(uint32 elapsed);
	bool doSetScene(const Entrance &entrance);
	Scene *findScene(int sceneId);
	/** findSceneEnsureLoaded (446900): findScene, then the loader loads the scene (200408) */
	Scene *findSceneEnsureLoaded(int sceneId);
	/** The scene if it is loaded already (findScene loads it otherwise); the inventory is scene 0 */
	Scene *findLoadedScene(int sceneId);

	// CGame +72: the stack of scenes; PushScene puts dialogs over it. _currentScene is its first scene
	Common::Array<Scene *> _sceneStack;
	Scene *getCurrentScene();
	Scene *getSceneInStack(uint index);
	bool isSceneInStack(int sceneId) const;
	void removeSceneInStack(uint index);
	void pushScene(int sceneId);
	void popScene();
	/** CGame::IsInventoryRendered / IsInventoryEnabled: asked of the current scene controller */
	bool isInventoryRendered();
	bool isInventoryEnabled();
	/** CGame::OnStartQueue (FCD3C) / OnStopQueue (FCD96) */
	void onStartQueue(uint32 queueId, uint32 sceneId);
	void onStopQueue();
	/** CGame +64: the scenes entered, written into game.sav */
	Common::List<Scene *> _loadList;
	/** CGame::CanAddSceneInLoadList (FC20A): false also when the scene only moves to the end */
	bool canAddSceneInLoadList(Scene *scene);
	/** CGame::AddSceneInLoadList (FC25C) and AddScenesInLoadList (FC2F8) */
	void addSceneInLoadList(Scene *scene);
	void addScenesInLoadList();
	/** CGame::GetSavePath (FCC8C), GetXmlData (FC314), SetXmlData (FC400) */
	Common::String getSavePath(bool temp) override;
	void getXmlData(Common::String &text) override;
	void setXmlData(const XmlNode &node) override;
	/** The event handling of the current scene: its controller, then its GUI */
	bool handleSceneEvent(const Common::Event &event, GuiManager *manager);
	/** CGame::OnMouse*: the mouse event goes to the inventory scene */
	void sendInventoryMouseEvent(const Common::Event &event);
	/** The inventory is enabled and the mouse event is over it (CInventory::Hit) */
	bool inventoryHitByMouseEvent(const Common::Event &event);
	/** CGame::Render for a stack with dialogs: the scenes visible through the ones above (putPrev) */
	void renderSceneStack();
	/** CGame::OnMouse*, OnKeyUp for the current scene of a stack with dialogs */
	bool handleSceneStackEvent(const Common::Event &event);
	/** CGame::OnKeyDown (FC9C8), OnChar (FCA34), OnKeyUp (FCA84): Android key codes */
	void onKeyDown(uint32 key);
	void onChar(char ch);
	void onKeyUp(uint32 key);
	/** A dialog is shown over the scene: a modal object, or (Android) a scene pushed on the stack */
	bool isDialogShown() const { return _modalObject || _sceneStack.size() > 1; }
	void setSceneMusicParameters(GameVar *var);
	int convertScene(int scene);
	int getSceneEntrance(int scene);
	int getSceneFromTag(int tag);

	Common::Archive *_currArchive;
	/** The id of the animation whose movement is being loaded (dword_45D578 of the 1997 builds) */
	uint16 _loadOwnerId;

	void openMap();
	void openHelp();
	void openMainMenu();

	PictureObject *_arcadeOverlay;
	PictureObject *_arcadeOverlayHelper;
	int _arcadeOverlayX;
	int _arcadeOverlayY;
	int _arcadeOverlayMidX;
	int _arcadeOverlayMidY;

	void initArcadeKeys(const char *varname);
	void processArcade(Command *ex);
	void winArcade();
	void setArcadeOverlay(int picId);
	int drawArcadeOverlay(int adjust);

	void getAllInventory();

	Common::ScopedPtr<Fullpipe::Lift> _liftManager;
	AniObject *_lastLiftButton;
	MessageQueue *_liftEnterMQ;
	MessageQueue *_liftExitMQ;
	AniObject *_lift;
	int _liftX;
	int _liftY;

	int lift_getButtonIdP(int objid);
	int lift_getButtonIdH(int objid);
	int lift_getButtonIdN(int objid);
	void lift_setButton(const char *name, int state);
	/** Android: opens the panel with the buttons of the lift of the scene (CLift::SwitchToBigView) */
	/** CSingleton<CLift>::GetInst (Android; the Windows game has the lift_ functions) */
	Fullpipe::Lift &lift();
	void lift_init(Scene *sc, int qu1, int qu2);
	void lift_setButtonStatics(Scene *sc, int buttonId);
	void lift_exitSeq(Command *ex);
	void lift_closedoorSeq();
	void lift_clickButton();
	void lift_walkAndGo();
	void lift_goAnimation();
	void lift_animateButton(AniObject *button);
	void lift_startExitQueue();
	void lift_hoverButton(Command *ex);
	bool lift_checkButton(const char *varname);
	void lift_openLift();

	GameVar *_musicGameVar;
	Audio::SoundHandle _soundStream1;
	Audio::SoundHandle _soundStream2;
	Audio::SoundHandle _soundStream3;
	Audio::SoundHandle _soundStream4;

	bool _stream2playing;

	GameObjHMap _gameObjH;

	Common::SharedPtr<TextContainer> _textContainer;
	Common::StringMap _retranslation;
	Common::HashMap<Common::String, Common::SharedPtr<BitmapFont> > _fonts;
	Common::Array<BitmapFont *> _fontList; // CFontController: the order of GetFont

public:

	bool _isSaveAllowed;
	bool _sceneSetting = false; // CGame +28: DoSetScene is running

	Common::Error loadGameState(int slot) override;
	Common::Error saveGameState(int slot, const Common::String &description, bool isAutosave = false) override;
	Common::String getSaveStateName(int slot) const override;

	bool canLoadGameStateCurrently(Common::U32String *msg = nullptr) override;
	bool canSaveGameStateCurrently(Common::U32String *msg = nullptr) override;

	// the extension block of a savegame of an XML project (fullpipe/mobile/savesections.cpp)
	void writeSaveSections(SaveExtension &extension);
	void syncSaveSection(uint32 tag, Common::Serializer &serializer);
	// CSettings::Load (19F210); false when the save has no scene to enter
	bool readSaveSections(const SaveExtension *extension, GameVar *objectStates);
	/** CGame::SaveXml (FCEB0), then the autosave of the ScummVM that carries the files (D60) */
	void saveXml(bool temp) override;
	/** The files of the Player folder are the sections SCNE of a save */
	void saveGameXml(bool temp);
	void writeSaveFiles(SaveExtension &extension);
	void readSaveFiles(const SaveExtension *extension);
	/** CGame::LoadXml (FCDD8) */
	void loadXml(bool temp) override;
	/** CGame::CleanXml (FCF9E) */
	using GObject::cleanXml;
	void cleanXml(bool settings);
	/** the engine asked to quit or to return to the launcher: the autosave of the period (not at 0) */
	void autosaveOnQuit();
	bool _savingXml = false; // CGame::SaveXml is running: the autosave inside it finds the files written
	bool hasFeature(EngineFeature f) const override;

};

extern NGIEngine *g_ngi;

/** The cursor callback of the scenes without their own: the common cursor of the engine */
int defaultUpdateCursor();
extern Fullpipe::Vars *g_vars;

} // End of namespace NGI

#endif /* NGI_FULLPIPE_H */

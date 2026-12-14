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

#ifndef NGI_PILOT7_FRAMEWORK_H
#define NGI_PILOT7_FRAMEWORK_H

#include "common/scummsys.h"

#include "common/array.h"
#include "common/path.h"
#include "common/rect.h"
#include "common/str.h"

#include "ngi/objects.h"
#include "ngi/behavior.h"
#include "ngi/scene.h"

// The framework of pilot7.exe (0x401000 to 0x42F000); names are those of the IDB

namespace NGI {

class AniObject;
class BaseModalObject;
class Command;
class GameVar;
class MfcArchive;
class PictureObject;
class Scene;
class StaticPhase;
class Texture;
struct Entrance;
struct WinPreloadItem;

namespace Pilot7 {

// ---- E: shared engine and engine side classes ----

// GameVar attribute accessors (44CA40 to 44CED0). The originals accept a null node (result 0),
// the GameVar members do not: these wrappers keep the original contract.
inline GameVar *GameVar_getChildByAttrString(GameVar *var, const char *name, const char *value) {
	return var ? var->getChildByAttrString(name, value) : nullptr;
}

inline GameVar *GameVar_getChildByAttrInt(GameVar *var, const char *name, int value) {
	return var ? var->getChildByAttrInt(name, value) : nullptr;
}

inline GameVar *GameVar_getAttr(GameVar *var, const char *name) {
	return var ? var->getAttr(name) : nullptr;
}

inline int GameVar_getAttrAsInt(GameVar *var, const char *name) {
	return var ? var->getAttrAsInt(name) : 0;
}

inline double GameVar_getAttrAsFloat(GameVar *var, const char *name) {
	return var ? var->getAttrAsFloat(name) : 0.0;
}

inline const char *GameVar_getAttrAsString(GameVar *var, const char *name) {
	return var ? var->getAttrAsString(name) : nullptr;
}

inline bool GameVar_addAttr(GameVar *var, GameVar *attr) {
	return var ? var->addAttr(attr) : false;
}

inline bool GameVar_setAttrAsInt(GameVar *var, const char *name, int value) {
	return var ? var->setAttrAsInt(name, value) : false;
}

inline bool GameVar_setAttrAsString(GameVar *var, const char *name, const char *value) {
	return var ? var->setAttrAsString(name, value) : false;
}

// Layer of a ScrollScene (64 byte record of 43EAD0), the first 32 bytes are the spec
struct ScrollLayerSpec {
	int _id;            // +0 picture or animation
	int _interval;      // +4 ms between two steps
	int _cycleTicks;    // +8 steps of a cycle
	int _flags;         // +12 bit 1 moves the objects with the layer, bit 2 draws from here after them
	int _cycleDistance; // +16 distance of a cycle
	int _step;          // +20 distance of a step
	int _x;             // +24
	int _y;             // +28
};

struct ScrollLayer : ScrollLayerSpec {
	Texture *_picture;  // +32
	int _timer;         // +36
	int _counter;       // +40
	int _distance;      // +44
	int _posX;          // +48
	int _posY;          // +52
	int _width;         // +56
	int _height;        // +60
};

/** ScrollScene (vtable 468CFC, 0x108 bytes): scenes 302, 309 and 312 */
class ScrollScene : public Scene {
public:
	ScrollScene();

	/** ScrollScene_addLayer (43EAD0): false when the id is no picture or animation of the scene */
	bool addLayer(const ScrollLayerSpec &spec);
	/** ScrollScene_removeLayer (43ED30) */
	bool removeLayer(int index);
	/** ScrollScene_getLayerSpec (43ED90): the spec is zeroed when the index is out of range */
	bool getLayerSpec(int index, ScrollLayerSpec &spec) const;
	/** ScrollScene_setLayerSpec (43EDE0) */
	bool setLayerSpec(int index, const ScrollLayerSpec &spec);
	/** ScrollScene_buildDrawList (43EE20): the pictures but the first and the layers, the anis */
	void buildDrawList();
	/** ScrollScene_sortDrawList (43EEF0) */
	void sortDrawList();
	/** ScrollScene_isLayerObject (43F040) */
	bool isLayerObject(int id) const;
	/** ScrollScene_setupTiles (43F080): first tile, repeated tile, last tile, repeat count */
	bool setupTiles(const int spec[4]);
	/** ScrollScene_clearLayers (43F180) */
	bool clearLayers();
	/** ScrollScene_moveObjects (43F1C0) */
	void moveObjects(int dx, int dy);
	/** ScrollScene_setFrozen (43F230) */
	void setFrozen(bool frozen);
	/** ScrollScene_clampScroll (43F260) */
	void clampScroll();

	void render(bool clear = true) override;
	void draw() override;
	bool update(int counterdiff) override;

	/** +196, +200: the position of the camera */
	int _scrollX;
	int _scrollY;
	Common::Array<ScrollLayer> _layers;
	/** +224 to +236: the spec of setupTiles */
	int _tileSpec[4];
	/** +252: the pictures and animations to draw */
	Common::Array<VisibleObject *> _drawList;
	/** +260: low nibble 1 draws nothing, 2 layers, 4 tiles; bit 0x100 freezes the update */
	int _mode;

private:
	void sortDrawListRange(int lo, int hi);
	void drawLayer(const ScrollLayer &layer);
	void drawObjectList();
};

/** The viewports of SplitScene at +196: source and destination rects of both halves, divider id */
struct SplitViewports {
	int _src1[4];       // left, top, right, bottom
	int _dest1[4];
	int _src2[4];
	int _dest2[4];
	int _dividerId;
};

/** SplitScene (vtable 468D30, 0x10C bytes): scene 301, two views of the scene side by side */
class SplitScene : public Scene {
public:
	SplitScene();

	/** SplitScene_setViewports (43F680) */
	bool setViewports(const SplitViewports &viewports);

	void render(bool clear = true) override;
	void draw() override;

	SplitViewports _viewports;
	/** +264: the texture of the divider picture, null without one */
	Texture *_divider;
};

// Behaviour controller of the 2004 engine: BehaviorController::initBehavior, updateBehavior and
// updateStaticAniBehavior of the engine call these when g_ngi->usesEngine2004(). F1 calls
// g_ngi->_behaviorManager->initBehavior(scene, sceneVar) in doSetScene and ->update() per frame
// (405560). A move keeps its queue in _messageQueue, its movement (flag 4) or sound (flag 8, 0x10
// looped) id in _movementId; delays and counters compare unsigned.
int BehaviorMove_init(BehaviorMove *move, GameVar *var, Scene *scene);
uint32 BehaviorEntry_init(BehaviorAnim *entry, GameVar *var, Scene *scene, AniObject *ani);
void BehaviorAni_initObjectBehavior(BehaviorAni *behavior, GameVar *var, Scene *scene, AniObject *ani);
void BehaviorAni_initAmbientBehavior(BehaviorAni *behavior, GameVar *var, Scene *scene);
void BehaviorController_initBehavior(BehaviorController *controller, Scene *scene, GameVar *var);
void BehaviorController_updateBehavior(BehaviorAni *behavior, BehaviorAnim &entry);
void BehaviorController_updateStaticAniBehavior(AniObject *ani, uint32 counter, const BehaviorAnim &entry);

/** Scene_setAniStaticsById (4049D0): the scene is current while the ani takes the statics */
void Scene_setAniStaticsById(Scene *scene, int aniId, int staticsId);

/** loadVarsFromVarFile (44D490): the root GameVar of a var file (MFC archive), null without it */
GameVar *loadVarsFromVarFile(const Common::Path &path);

/** createSceneObjectByClass (405EB0): 301 SplitScene, 302, 309 and 312 ScrollScene, else Scene */
Scene *createSceneObjectByClass(int sceneId);

// ---- F2 ----

// profile (0x4762A8): the scores of the 20 scenes; `this` is the first argument
struct ProfileEntry {
	int room;
	int scene;
	int ammo[2];
	int score[2];
	int best[2];
	int flags; // SCRCTL_ bits: 1 DONTRESETPLAYER1, 2 LINKTOPLAYER0, 4 FORCERESETPLAYER1, 8 UNBREAKABLE
};

struct Profile {
	GameVar *scoring;   // +4  node SCORING
	GameVar *roomNode;  // +8  node SCR_ROOM of the current entry
	GameVar *sceneNode; // +12 node SCR_SCENE of the current entry, 0 on room level
	int cur;            // +16 index of the current entry, -1 none
	ProfileEntry entries[20]; // +20
	int playerFlag[2];  // +740 per player temporary flags (cleared on scene entry)
	int finished;       // +748 the game is finished
};

extern Profile *g_profile;

int profile_addScore(Profile *p, int player, int value);
int profile_addBonus(Profile *p, int player);
int profile_useAmmo(Profile *p, int player, int count);
int profile_enterScene(Profile *p, int id);
int profile_init(Profile *p, GameVar *project);
int profile_enterRoom(Profile *p, int roomId);
void profile_setScore(Profile *p, int player, int value);
int profile_getAmmo(Profile *p, int player);
int profile_isLeading(Profile *p, int player);
int profile_getScore(Profile *p, int player);
void profile_drawScoreDigits(Scene *scene, int oldValue, int newValue, int firstCopy);
void profile_showRoomScores(Profile *p, Scene *scene, int player);
void profile_setPlayerFlag(Profile *p, int player, int value);
int profile_getPlayerFlag(Profile *p, int player);
int profile_relink(Profile *p, GameVar *project);
// the archive of a save: loading replaces SCORING; false when the archive has none
bool profile_serialize(Profile *p, MfcArchive &archive, bool loading);
int profile_getRoomOf(Profile *p, int id);
int profile_getCurrentId(Profile *p);
int profile_playerBeat(Profile *p, int a, int b);
void profile_setRoomBest(Profile *p, int player, int value);
int profile_getRoomState(Profile *p, int id);
int profile_setRoomState(Profile *p, int id, int state);
int profile_getRoomTotal(Profile *p, int player);
void profile_setFinished(Profile *p, int flag);
int profile_isFinished(Profile *p);
int profile_abandonScene(Profile *p);
int profile_isSceneDone(Profile *p, int player, int sceneId);

// the info panel (HUD, scene 379), 0x407BF0 to 0x408A70; the global is g_infoPanel
struct InfoPanel {
	int enabled;               // +8
	Texture *panelBg;          // +12 picture 383
	Texture *scoreIcon;        // +16 picture 3325
	Texture *scoreIconActive;  // +20 picture 3324
	Scene *scene;              // +24 scene 379
	int panelHeight;           // +28
	int iconPos[2][2];         // +32/+36 and +48/+52
	int digitPos[2][2];        // +40/+44 and +56/+60
	int digitSpacing;          // +64
	int active[2];             // +76/+80
	Texture *ammoBgr;          // +84
	Texture *ammoCounterBg;    // +88 picture 3377
	Texture *ammoIcon;         // +92
	Texture *ammoIcon2;        // +96
	Texture *timerBg;          // +100 picture 3378
	int ammoIconOfs[2];        // +104/+108
	int twoPlayers;            // +112 bTwoPlayers
	int timer;                 // +116 bTimer
	int progress;              // +120 nIdProgressBar1 set
	int hideScore;             // +124 bHideScore
	int progressIdx[2];        // +128/+132
	Texture *helpIcon;         // +136
	int helpIconX;             // +140
	int helpIconY;             // +144
	int helpAlpha;             // +148
	int helpCount;             // +152
	int helpState;             // +156
	AniObject *digits[6];      // +160 ani 3326 copies 0..5
	StaticPhase *digitTable[10];  // +184 ammo digits '0'..'9' (0x40 table of movement 3371)
	StaticPhase *timerTable[10];  // +224 timer digits '0'..'9' (movement 3374)
	StaticPhase *progressTable[2][24]; // +256 and +336
	int progressCount;         // +424 frames of the progress bar + 1
	char ammoText[20];         // +428
	char timerText[2][20];     // +448 and +468
	PictureObject *helpPicture; // +488 picture 3322
};

extern InfoPanel *g_infoPanel;

InfoPanel *InfoPanel_ctor();
void InfoPanel_init(InfoPanel *p, int unused);
int InfoPanel_draw(InfoPanel *p);
void InfoPanel_refresh(InfoPanel *p);
void InfoPanel_setScoreDigits(InfoPanel *p, int value, int left, int active);
int InfoPanel_loadSettings(InfoPanel *p, GameVar *node);
void InfoPanel_drawAmmoCount(InfoPanel *p);
void InfoPanel_drawTimer(InfoPanel *p, int x, int y, const char *text);
void InfoPanel_setTimerText(InfoPanel *p, int player, int value);
void InfoPanel_setProgress(InfoPanel *p, int player, int percent);
int InfoPanel_update(InfoPanel *p);
int InfoPanel_handleMessage(InfoPanel *p, Command *cmd);

GameVar *project_getSceneVar(int sceneId);

// the dialogs of the framework (menus.cpp)
void openOptionsMenu();
void openLevelQuitMenu();
void modal_onClose(BaseModalObject *modal);
const char *scoring_getDifficulty();
int scoring_setDifficulty(const char *difficulty);

// the title, the end of the game and the credits (intro.cpp)
extern int g_titleActive;
extern int g_introBlack;
extern int g_firstTitleRun;
void intro_setFinished();
void credits_playOutro(BaseModalObject *credits);
void credits_openMenu();

// The modal stack (47612C is _modalObject, previous is _parentObj); updateScreen (401660)
void modalOpen(BaseModalObject *modal);
bool modalActive();
void modalClosed();

// The saves, mapped onto the ScummVM slots (0 to 6 of the dialogs, 10 of the finished game)
bool saveGame(int slot, const Common::String &description);
bool loadGame(int slot);
bool canSaveGame();
void saveGameToFile(int slot);
void loadGameFromFile(int slot);

// ---- end F2 ----
// ---- F1: loader, doSetScene, frame step, input, cursor, sound, message handler, game state ----
// "this" of the originals is the first argument; the singleton g_profile is implied.

// Windows virtual key codes of the keys the game looks at (_param of a key Command)
enum {
	kVkEscape = 27,
	kVkSpace = 32,
	kVkS = 83,
	kVkF1 = 112,
	kVkF12 = 123
};

// Globals (IDB names and addresses)
extern GameVar *g_gameVarRoot; // 4765DC: the project vars (pilot7.var)
extern GameVar *g_sceneVars; // 4765E0: the SCENE var of the current scene
extern int g_gameState; // 4762A0, set by game_setState
extern int g_gameSubState; // 4762A4
extern int g_frameMs; // 4711BC: 1000 / fps, the dt given to GameLoader::updateContent
extern bool g_frameThrottle; // 471100: draws only when a frame period has passed (cheat FASTER toggles it)
extern bool g_cheatPicker; // 4765F0: cheat GUBED toggles it (the options menu shows the scene picker)
extern bool g_fmodEnabled; // 473AFC: music is available (FMOD in the original, the mixer here)
// 476124 is _updateScreenCallback, g_sceneTickCallback (476128) is _updateCursorCallback
extern void (*g_sceneLoadSettingsCallback)(Scene *sc, GameVar *var); // 4765D4
extern void (*g_sceneOverlayCallback)(); // 4765D8: drawn by overlay_drawHudAndScene after the HUD

// Game state (406110, 406130)
int game_setState(int state, int subState);
int game_getState();

// Frame rate (402710): fps -> g_frameMs and the frame period
void setFrameRate(int fps);
// updateGame (4032C0): true when a frame has to be run, elapsedMs since the last one
bool updateDue(uint32 elapsedMs);
// the pause of a pass of the main loop in ms, cut to the time left in the frame
uint32 passDelay(uint32 elapsedMs);

// Project vars (406140, 406180, 406DD0, 406070, 4061C0)
GameVar *loadProjectVars();
bool project_reloadVars();
GameVar *project_getSceneVar(int sceneId);
bool scene_applyDifficultyOverrides(GameVar *sceneVar);
bool scene_loadVarsAndSettings(Scene *sc);
// scene_noSettings (42C3B0): the loadSettings of the scenes that have none
void scene_noSettings(Scene *sc, GameVar *var);

// Start and scenes (406A60, 406DF0, 407A20, 406370, 406C60, 406D60, 406980)
bool load(int boot);
bool doSetScene(const Entrance &entrance);
bool preloadCallback(WinPreloadItem &pre, int flag);
void switchSceneWithLoading(int sceneId);
bool restartGame();
bool restartGameKeepScene();
bool usesEstonianExe();
void GameLoader_freeMem();
void initCursors();

// Input and messages (401950, 406790, 406640, 403C50)
// updateEvents: the events of the window (mainWindowProc)
bool updateEvents();
int framework_messageHandler(Command *cmd);
void cheatCodeInput(int key);
void updateCursorCommon();

// Music and sound (42D170 to 42D7D0), the mixer instead of FMOD
bool initSound();
bool stopAllSoundStreams();
void music_onTrackEnd();
bool startSoundStream1(const Common::Path &path);
bool stopSoundStream2();
bool shutdownSound();
bool setMusicVolume(int volume);
int getMusicVolume();
bool snd_toggleMute(bool mute);
bool music_sameTrackList(GameVar *sceneVar);
bool music_load(GameVar *sceneVar);
void music_tick();
// The settings: loadVolumeFromRegistry (401420), storeVolumeToRegistry (4014E0)
void loadVolumeFromRegistry();
void storeVolumeToRegistry();

// ---- F1: what this lane calls and the other lanes define ----

// the HUD (InfoPanel, 0x1EC bytes); g_infoPanel (4765E8)
struct InfoPanel;
extern InfoPanel *g_infoPanel;
int overlay_drawHudAndScene();
// From the scene lanes: the overlays of scenes 302, 312 and 318 (g_sceneOverlayCallback)
void scene02_drawProgress();
void scene12_drawProgress();
void scene18_drawProgress();

// ---- S2 ----

// The fencer of scene 10 (Fencer, vtable 4685E0, 0x9C bytes; player 478638, computer 478598)
struct Fencer {
	int _lives;				// +4
	int _nMaxLives;			// +8
	int _nMouseSensivity;	// +12
	int _flags;				// +16 bit 1 the computer plays, bit 2 busy
	AniObject *_ani;		// +20
	Fencer *_opponent;		// +24
	int _aniId;				// +28
	int _uIdStepFw;			// +32
	int _uIdStepBk;			// +36
	int _uIdPrick;			// +40
	int _uIdPrickFw;		// +44
	int _uIdBlock;			// +48
	int _uIdBlockBk;		// +52
	int _uIdWound;			// +56
	int _uIdDie;			// +60
	int _uIdStaticsNorm;	// +64
	int _nPrickDx;			// +68
	int _nWoundDist;		// +72
	int _nMinDist;			// +76
	int _nCenterOfsDx;		// +80
	int _nStateDelay;		// +84
	int _nOffenseParam;		// +88
	int _nDefenseParam;		// +92
	int _nFlexibility;		// +96
	int _aggression;		// +100
	int _awareness;			// +104
	int _nMaxAwareness;		// +108
	int _nMinAwareness;		// +112
	int _nMaxAggression;	// +116
	int _nMinAggression;	// +120
	int _nWoundAggressionInc;	// +124
	int _nWoundAwarenessInc;	// +128
	int _nAttackAggressionInc;	// +132
	int _nAttackAwarenessInc;	// +136
	int _nMaxPricksSkipped;	// +140
	int _pricksSkipped;		// +144
	int _stateTimer;		// +148
	int _centerX;			// +152
};

// `this` is the first argument
void Fencer_ctor(Fencer *f);
void Fencer_dtor(Fencer *f);
void Fencer_init(Fencer *f);
int Fencer_load(Fencer *f, GameVar *node);
void Fencer_addAwareness(Fencer *f, int value);
void Fencer_addAggression(Fencer *f, int value);
void Fencer_attack(Fencer *f);
void Fencer_block(Fencer *f);
int Fencer_getHit(Fencer *f);
void Fencer_reactToAttack(Fencer *f);
void Fencer_update(Fencer *f);

// ---- end S2 ----
// ---- S4 ----
// The locker rooms (cloak.cpp): the walk of the hero to a queue and the random sound
MessageQueue *cloak_buildWalkQueue(AniObject *walker, int heroId, int z, int accuracy, int x, int y, int goalX, int goalY, int queueId);
void cloak_walkTo(AniObject *walker, AniObject *hero, int heroId, int z, int accuracy, int queueId);
void cloak_playRandomOf4(int a, int b, int c, int d);
// ---- end S4 ----

} // End of namespace Pilot7

} // End of namespace NGI

#endif

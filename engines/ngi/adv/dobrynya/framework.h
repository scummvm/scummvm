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

#ifndef NGI_DOBRYNYA_FRAMEWORK_H
#define NGI_DOBRYNYA_FRAMEWORK_H

#include "common/array.h"
#include "common/rect.h"
#include "common/scummsys.h"
#include "common/str.h"

#include "ngi/ngi.h"
#include "ngi/adv/popovich/framework.h"
#include "ngi/adv/popovich/ui.h"

// Code of dobrynya.exe; names are those of its IDB

namespace NGI {

class AniObject;
class BaseModalObject;
class CObject;
class Command;
class GameLoader;
class GameVar;
class Interact;
class InteractionController;
class Inventory2;
class MctlCompound;
class MessageQueue;
class MotionController;
class PictureObject;
class Scene;
class Texture;
class VisibleObject;
struct Entrance;
struct WinPreloadItem;

namespace Dobrynya {

// game_init of the exe: the start of the game
bool load(int boot);

// The scene objects of the global array 493CB4 (count 493CB8), registered by the init of a scene
// Slots of the original: +4 render, +8 init(scene), +12 handleMessage, +16 release, +20 step,
// +24 update, +28 L up, +32 L down, +36 R down, +40 R up
class SceneObject {
public:
	virtual ~SceneObject() {}

	// +4: the base is a nullsub in most classes
	virtual void render() {}
	// sceneObject_initDefault (4184B0): 1 for the generic object, 0 drops the object
	virtual bool init(Scene *scene);
	// sceneObject_handleMessage (407A60): the messages 29, 30, 33, 38 and 108 go to the slots
	virtual bool handleMessage(Command *cmd);
	// sceneObject_unregister (407B40): leaves the array, deleteObject deletes it
	virtual void release(bool deleteObject);
	// +20: the step of the scene 63 loop (scene63_draw 41A560), a nullsub in the other classes
	virtual void step(int ms) {}
	// +24: the per frame update with the time of the message
	virtual void update(int elapsed) {}
	virtual void onLeftUp() {}
	virtual void onLeftDown() {}
	virtual void onRightDown() {}
	virtual void onRightUp() {}
};

// the global array of the scene objects (493CB4, count 493CB8)
Common::Array<SceneObject *> &sceneObjects();
// frees the array itself (the exit of the game)
void sceneObjects_destroy();

// sceneObjects_clear (404230): deletes every object and empties the array
void sceneObjects_clear();
// sceneObjects_render (40B560): the frame callback of the scenes with scene objects
void sceneObjects_render();
// sceneObject_removeAndDelete (41D1A0): the object that is in the array leaves it and is deleted
void sceneObject_removeAndDelete(SceneObject *object);
// depthList_handleMessage (4081B0): the base handler, then 1188 and 1189 set or clear the switch
// at +28 of the object (the depth sort of its class)
bool sceneObject_handleMessage2(SceneObject *object, int *depthSort, Command *cmd);
// sceneHandler_forwardOnly (4153D0): the handler of the scenes that only forward the messages
int sceneHandler_forwardOnly(Command *cmd);
// sceneCursorCallback_default (412910): no cursor of the scene
int sceneCursorCallback_default(int *cursor, int objectId, CObject *arg3);

// The globals of the framework (addresses of the original)
extern AniObject *g_dobAni; // 493C68: ANI_DOBRYNYA 377
extern AniObject *g_eliAni; // 493C6C: ANI_ELISEI 378
extern AniObject *g_heroAni; // 493C48
extern Scene *g_inventoryScene; // 493C40
extern Scene *g_loadingScene; // 493C44: SC_LDR 373
extern int g_scrollSpeed; // 4915D8: 4, 6 after doSetScene
extern bool g_inventoryEnabled; // 48FB48: the inventory and its hover cursor, off on the mini game scenes
extern bool g_debugMenu; // 493C74: cheat GUBED, read by the main menu
// The callbacks of the scene that doSetScene sets (493C54, 493C58, 493B04)
extern int (*g_sceneCursorCallback)(int *cursor, int objectId, CObject *arg3);
extern bool (*g_sceneEnterCallback)(Scene *scene, GameVar *var);
extern void (*g_sceneFrameCallback)();

// The start and the scenes (404290 to 4056E0)
// preload_unloadUnused (404860), scene_preloadMovements (4048D0)
void preload_unloadUnused();
void scene_preloadMovements(int sceneId);
// game_newGame (404680): SC_11 with the queue QU_SC11_GAMESTART
bool game_newGame();
bool restartGame();
// game_free (404790), named GameLoader_freeMem in the IDB
void GameLoader_freeMem();
// the factory of the scenes (403500)
Scene *createSceneObject(int sceneId);
// doSetScene (4049D0) and preloadCallback (4056E0)
bool doSetScene(const Entrance &entrance);
bool preloadCallback(WinPreloadItem &pre, int percent);

// The scene picker of the authors, SC_DBGMENU 371: one button per scene of the game
class DbgMenu : public Popovich::UiScreen {
public:
	// dbgMenu_ctor (420710)
	DbgMenu();

	// dbgMenu_handleMessage (4212F0)
	bool handleMessage(Command *cmd) override;
};

// The game (403480 to 403D10)
int game_cursorCallback(int *cursor, int objectId, CObject *arg3);
void game_openMenu();
void cheat_typeKey(char key);
int game_messageHandler(Command *cmd);
// updateCursorCommon (406230): the cursor, the object and its id under the pointer
void updateCursorCommon();
// game_onEndModal (403670): the modal on top has ended, the one that follows is the result
BaseModalObject *game_onEndModal(BaseModalObject *modal);
void modalClosed();

// scene370_initScene (420200): the intro movies and the logo of the main menu
void scene370_initScene();

// The message handlers (43F3B0, 43A070, 43A9E0): the shared handler 4 calls the helpers
int global_messageHandler3(Command *cmd);
// kind 1: the movement -1 is replaced by a random one of the animation
void messageHandler4_pickRandomMovement(Command *cmd);
// kinds 6, 5 and 27 when the scene has no animation of the id: the picture of the id
bool messageHandler4_hidePicture(Command *cmd);
bool messageHandler4_showPicture(Command *cmd);
// kind 23: the head of the queue of the animation is posted, a queue command is marked first
bool messageHandler4_postQueueHead(Command *cmd);

// The engine core functions
// behavior_pickRandomMoveForAni (42A8A0): the movement of a random allowed move of the ani, or -1
int behavior_pickRandomMoveForAni(int aniId);
// the dword at +376 of the GameLoader that the message 50 sets (442560 sets and clears it too)
void GameLoader_setField376(int value);

// rand_range (4128D0): called as (low, high), the result is in about (low, high]
int rand_range(int a1, int a2);
// round_float (4504C0): rounds half down
int round_float(float value);

class Menu;

// ui.cpp, menus.cpp: the menus and dialogs of the exe; the classes are in dobrynya/ui.h
// mainmenu_drawBackground (4201D0): the frame callback of SC_MAINMENU, a black screen
void mainmenu_drawBackground();
// menu_create (4213E0): the main menu without a disabled button
Menu *menu_create();

// The settings and the saves of popovich (the code is the same: 403A30 to
// 403A60 are the getters and setters of two words, 401410 stores the same four values, 4058B0 and
// 405960 are the ScummVM slots)
using Popovich::settings_setDetailLevel;
using Popovich::settings_getDetailLevel;
using Popovich::settings_getShowSubtitles;
using Popovich::settings_setShowSubtitles;
using Popovich::storeVolumeToRegistry;
using Popovich::saveGame;
using Popovich::loadGame;

// geometry.cpp: small helpers of the scene code
// isPointOnScreen (405D30): the point lies strictly inside the window rectangle
bool isPointOnScreen(int x, int y);
// logicVar_isState (408210), logicVar_setState (408240)
bool logicVar_isState(const char *name, const char *state);
void logicVar_setState(const char *name, const char *state);
// ani_getCenterRect (408CB0): the rectangle of the size of the ani around its position
Common::Rect ani_getCenterRect(AniObject *ani);
// segmentsIntersect (4097F0): the segments (x1, y1)-(x2, y2) and (x3, y3)-(x4, y4) cross
bool segmentsIntersect(float x1, float y1, float x2, float y2, float x3, float y3, float x4, float y4);
// geom_angleAt (418DF0): the angle at the vertex (x2, y2) between (x1, y1) and (x3, y3)
double geom_angleAt(int x1, int y1, int x2, int y2, int x3, int y3);

// grid.cpp: CMctlGrid of dobrynya (vtable 483E88), cells set by the scene XML
class MctlGrid : public Popovich::MctlGrid {
public:
	// MctlGrid_ctor (44CF20): the cell size is the grid size, loadXml sets the real ones
	MctlGrid(int width = 800, int height = 600);

	// MctlGrid_loadXml (44FDE0): cellX, cellY, NumCellsX, NumCellsY, nClickOffsetY
	int loadXml(GameVar *var) override;
	// MctlGrid_attachObject (44D2F0): the hero is above the scene y by the click offset of the grid
	void attachObject(AniObject *ani) override;
	// the grid reads getPos of the ani (vtable +48)
	Common::Point aniPos(AniObject *ani) const override;
	// MctlGrid_startMove (44D3C0): the queue runs only for an enabled controller
	bool runsQueues() const override { return _isEnabled; }
	// MctlGrid_makeQueue (44D520) has no shift of the target to the bottom of the grid
	bool shiftsTargetToGrid() const override { return false; }
	// MctlGrid_pointToCellFraction (450390, vtable +100): the cell and the fraction inside it
	virtual int pointToCellFraction(int x, int y, int *cell, float *fraction);
	// MctlGrid_cellFractionToPoint (450470, vtable +104)
	virtual int cellFractionToPoint(int *point, int col, int row, float fractionX, float fractionY);
	// MctlGrid_getCellSizePair (44D2D0)
	Common::Point getCellSizePair() const { return Common::Point(_cellWidth, _cellHeight); }
};

// round_float (4504C0)
int round_float(float value);

// perspective.cpp: CMctlPerspectiveGrid (vtable 483FB8), scene 25
struct PerspectiveParams {
	int _startRow; // +0
	int _endRow; // +4
	float _startScale; // +8
	float _endScale; // +12
	int _offsetX; // +16
	int _offsetY; // +20
	int _mainOffsetY; // +24
};

class MctlPerspectiveGrid : public MctlGrid {
public:
	// MctlPerspectiveGrid_ctor (4529A0)
	MctlPerspectiveGrid(int width = 800, int height = 600);

	// MctlPerspectiveGrid_attachObject (4536B0)
	void attachObject(AniObject *ani) override;
	// MctlPerspectiveGrid_loadXml (453610): fStartScale, fEndScale, nStartRow, nEndRow, nOffset*
	int loadXml(GameVar *var) override;
	// MctlPerspectiveGrid_setGridSize (453510), setCellSize (4534B0)
	void setGridSize(int width, int height) override;
	void setCellSize(int width, int height) override;
	// MctlPerspectiveGrid_getCellOfPoint (453460)
	Common::Point pointToCell(int x, int y) const override;
	// MctlPerspectiveGrid_snapToCell (453020), cellFractionToPoint (453110)
	int pointToCellFraction(int x, int y, int *cell, float *fraction) override;
	int cellFractionToPoint(int *point, int col, int row, float fractionX, float fractionY) override;
	// MctlPerspectiveGrid_buildPathPoints (454520), makeSegmentQueue (454920), makePathQueue (455280)
	void buildPathPoints(int startX, int startY, int targetX, int targetY, int flag, Common::Array<Popovich::GridPathPoint> &points,
		const Common::Array<Popovich::GridPathPoint> &cellPath) override;
	MessageQueue *makeSegmentQueue(int objIndex, int fromX, int fromY, int toX, int toY, int dir, int endDir, const Popovich::GridPathInfo *info = nullptr, int prevIndex = 0, int index = 0) override;
	MessageQueue *makePathQueue(const Popovich::GridPathInfo &info) override;

	// MctlPerspectiveGrid_setRows (452A90), setDepth (452AF0), setOffsets (452B40), setParams (452D30)
	int setRows(int startRow, int endRow);
	int setDepth(float startScale, float endScale);
	int setOffsets(int offsetX, int offsetY);
	int setParams(const PerspectiveParams &params);
	// MctlPerspectiveGrid_getBottomRightPixel (452D80), getTopPixel (452E70)
	Common::Point getBottomRightPixel() const;
	Common::Point getTopPixel() const;
	// MctlPerspectiveGrid_getScales (452F40), getRows (452F80), getParams (452FC0)
	int getScales(float *startScale, float *endScale) const;
	int getRows(int *startRow, int *endRow) const;
	int getParams(PerspectiveParams *params) const;
	// MctlPerspectiveGrid_getScaleAt (4532B0), unprojectToInt (453390)
	double getScaleAt(int x, int y) const;
	Common::Point unprojectToInt(int x, int y, int flag) const;
	// MctlPerspectiveGrid_rebuildTable (453790), project (454170)
	int rebuildTable();
	void project(float *result, float x, float y, int flag) const;

private:
	// MctlPerspectiveGrid_getCellQuad (453B90), findRowByY (453C40), findColByPoint (453CA0)
	int getCellQuad(float *quad, int col, int row) const;
	int findRowByY(int y) const;
	int findColByPoint(int row, int x, int y) const;
	// MctlPerspectiveGrid_isPointInQuad (453D90), getCellFraction (453FC0)
	static bool isPointInQuad(const float *quad, int x, int y);
	void getCellFraction(float *result, int col, int row, int x, int y) const;

	float _inverseStartScale; // +88
	float _inverseEndScale; // +92
	float _depth; // +96
	float _f100; // +100
	float _f104; // +104
	int _startRowY; // +108
	int _endRowY; // +112
	int _bottomY; // +116
	int _mainOffsetY; // +120
	int _i124; // +124
	int _i128; // +128
	int _i132; // +132
	int _i136; // +136
	int _i140; // +140
	Common::Array<float> _table; // +144: three floats per row (scale, y, x offset), rows + 1 entries
};

// perspective grid lookups of the scene 25 (42A760, 42A7D0, 42A810, 42A850)
MctlPerspectiveGrid *perspectiveGrid_findById(int aniId);
double perspectiveGrid_getScale(int aniId, int x, int y);
Common::Point perspectiveGrid_unprojectToInt(int aniId, int x, int y);
Common::Point perspectiveGrid_unprojectToIntBack(int aniId, int x, int y);

// messageQueue_setFinishCallback (43ABE0): dword_495CB0, called as a queue with flag 1 goes on
typedef void (*MessageQueueCallback)(MessageQueue *queue, int par);
void messageQueue_setFinishCallback(MessageQueueCallback callback);
// MessageQueue_next (4289B0): calls dword_495CB0(queue, 16) when it is set
void messageQueueCallback1(MessageQueue *queue, int par);

// behavior.cpp: BehaviorController additions of 200601
// BehaviorController_replaceMoveId (451FF0): the ambient moves with the id get the new one
void BehaviorController_replaceMoveId(BehaviorController *controller, int oldId, int newId);
// BehaviorController_pickRandomMoveForAni (452210): -1 for none
int BehaviorController_pickRandomMoveForAni(BehaviorController *controller, int aniId);
// behavior_pickRandomMoveForAni (42A8A0): on the controller of the game
int behavior_pickRandomMoveForAni(int aniId);

// interact.cpp: the interactions and the walk of a scene with several grids
// Interact_needsWalk (4490E0): true when the hero still has to walk to the point
bool Interact_isNear(AniObject *hero, int x, int y, const Interact *inter);
// Interact_canStartAt (4493E0)
bool Interact_canStartAt(const Interact *inter, AniObject *hero, VisibleObject *object);
// InteractionController_handleInteraction (448470)
int InteractionController_handleInteraction(InteractionController *controller, AniObject *subject, VisibleObject *object, int invId);
// MctlCompound_startMove (449C90, vtable +44) and MctlCompound_makeQueue (44A150, +48)
MessageQueue *MctlCompound_startMove(MctlCompound *compound, AniObject *ani, float x, float y, int fuzzyMatch, int staticsId);
MessageQueue *MctlCompound_makeQueue(MctlCompound *compound, AniObject *ani, float x, float y, int fuzzyMatch, int staticsId);

// xmlload.cpp: the loaders of the project and scene nodes of dobrynya
// Entrance_loadXml (455670), MctlCompound_createFromXml (455900), Scene_loadXmlNode (455E40)
void Entrance_loadXml(Entrance &entrance, GameVar *node);
MctlCompound *MctlCompound_createFromXml(GameVar *node);
void Scene_loadXmlNode(GameLoader *loader, GameVar *node);
// InteractionController_loadXml (4561A0), Inventory_loadXml (456360)
void InteractionController_loadXml(GameVar *node, InteractionController *controller);
void Inventory_loadXml(GameVar *node, Inventory2 *inventory);

// The reusable classes of the scene objects

// the functions that other code defines
extern int g_clickOffsetY; // 491F00: nClickOffsetY of the attached grid
// the inventory pool (493C4C +12, 32 byte records), the recipes of a record (+28, 16 bytes)
// segmentsIntersect (4097F0): the segments (x1, y1)-(x2, y2) and (x3, y3)-(x4, y4) cross
bool segmentsIntersect(float x1, float y1, int z1, float x2, float y2, int z2, float x3, float y3, int z3, float x4, float y4);
int inventoryPool_getCount();
int inventoryPool_getItemId(int index);
int inventoryPool_getRecipeCount(int index);
int inventoryPool_getRecipeItemId(int index, int recipe);
int inventoryPool_getRecipeFlags(int index, int recipe);
void inventoryPool_setRecipeFlags(int index, int recipe, int flags);

// ---- Elisei, the companion (406BE0 to 407760): the tihon_* of popovich with another layout ----

// one place where Elisei may stand: 16 bytes
struct EliseiSpot {
	int _x = 0;
	int _y = 0;
	int _flag = 0; // set by the pick of a spot
	uint16 _staticsId = 0;
};

class Elisei : public SceneObject {
public:
	int _spotIndex = 0; // +16
	int _fixedSpot = 0; // +20: walk to the spot _spotIndex instead of a random one
	int _enabled = 0; // +24: messages 1180 and 1181
	int _mctlIdElisei = 0; // +28
	int _mctlIdDobrynya = 0; // +32
	Common::Array<EliseiSpot> _spots; // +36
	int _idleTicks = 325; // +56
	int _idleLimit = 325; // +60
	int _walking = 0; // +64
	MotionController *_mctlDobrynya = nullptr; // +68
	MotionController *_mctlElisei = nullptr; // +72
	int _tolX = 80; // +76
	int _tolY = 20; // +80
	int _dobX = 0; // +84
	int _dobY = 0; // +88
	int _eliX = 0; // +92
	int _eliY = 0; // +96
	int _targetX = 0; // +100
	int _targetY = 0; // +104
	int _anyScreenSpot = 0; // +108: the spots off the screen count too
	int _hurryOffScreen = 0; // +112

	// elisei_ctor (406BE0)
	Elisei(int mctlIdElisei, int mctlIdDobrynya);
	// elisei_loadScenePositions (406CD0)
	void loadScenePositions(int sceneId);
	// elisei_setMctlDobrynya (406DC0), elisei_setMctlElisei (406DD0)
	void setMctlDobrynya(MotionController *mctl);
	void setMctlElisei(MotionController *mctl);
	// elisei_initScene (407500)
	bool init(Scene *scene) override;
	// elisei_handleMessage (406DE0)
	bool handleMessage(Command *cmd) override;
	// elisei_onFrame (406E20)
	void update(int ms) override;

	// elisei_retarget (4075A0)
	void retarget();
	// elisei_isFarFromTargetAndHero (407540)
	bool isFarFromTargetAndHero(int x, int y);
	// elisei_isOutsideBox (4075E0)
	bool isOutsideBox(int x, int y, int boxX, int boxY) const;
	// elisei_canWander (407630)
	bool canWander();
	// elisei_startWalk (4076D0)
	bool startWalk(int x, int y, int staticsId, Command *first, Command *last);
	// elisei_isScrollObject (407760)
	static bool isScrollObject();

private:
	// the two spot picks of elisei_onFrame: away from Dobrynya (406FA8) and the wander (4071A3)
	void moveAway();
	void wander();
	// the walk to the spot _spotIndex (407159)
	void walkToCurrentSpot();
};

// elisei_updateBlockedCells (4072C0)
void elisei_updateBlockedCells(AniObject *ani, MotionController *grid);

// ---- The depth list (407D50 to 408160): the objects of a scene sorted by the y of their feet ----

// depthEntry_ctor (407D50): 12 bytes
struct DepthEntry {
	VisibleObject *_object = nullptr; // +0
	byte _type = 0; // +4: 1 picture, 2 ani, 4 the y is made again at every sort
	int _y = 0; // +8

	DepthEntry(VisibleObject *object, bool dynamic, int y);
	// the y of the bottom of the picture or the middle of the ani (408090, 407D50)
	void updateY();
};

class DepthList : public SceneObject {
public:
	Common::Array<DepthEntry *> _entries; // +12
	int _enabled = 1; // +28

	// depthList_ctor (407E20)
	DepthList() {}
	// depthList_dtor (407E70)
	~DepthList() override;
	// depthList_add (407ED0)
	DepthEntry *add(VisibleObject *object, bool dynamic, int y);
	// depthList_handleMessage (4081B0): the messages 1188 and 1189 switch the sort
	bool handleMessage(Command *cmd) override;
	// depthList_sortAndAssignZ (408160)
	void update(int ms) override;
};

// ---- The ring selector, the digits, the number display and the countdown (408260 to 408C90) ----

// ring_ctor (408260): a list with a current entry that goes round
class Ring {
public:
	Common::Array<int> _items; // +4
	uint _current = 0; // +20

	// ring_getCurrent (408280), ring_next (408290), ring_prev (4082B0)
	int getCurrent() const;
	void next();
	void prev();
};

// one digit of a number display: 20 bytes
struct Digit {
	byte _value = 0; // +0
	int _x = 0; // +4
	int _y = 0; // +8
	AniObject *_ani = nullptr; // +12: the animation that shows the digit as frame value - 1
	int _field16 = 0; // +16

	// digit_ctorDefault (4082C0)
	Digit() {}
	// digit_init (408310)
	void init(byte value, int x, int y, int field16);
	// digit_clamp (408350)
	static byte clamp(uint value);
	// digit_draw (408370)
	void draw();
	// digit_setPos (408400), digit_setValue (408420), digit_getValue (408440)
	void setPos(int x, int y);
	void setValue(byte value);
	byte getValue() const;
};

// numDigits (408A70): the decimal digits of a number, at least 1
byte numDigits(int number);

// a number made of digits (the layout of numDisplay_ctor 408450)
class NumDisplay {
public:
	int _number = 0; // +0
	int _divisor = 1; // +4: 10 to the power of the digits - 1
	Common::Array<Digit> _digits; // +8
	int _x = 0; // +28
	int _y = 0; // +32
	int _spacing = 10; // +36
	AniObject *_ani = nullptr; // +40
	int _aniId = 0; // +44

	// numDisplay_ctor (408450)
	NumDisplay();
	// numDisplay_dtor (4084B0)
	~NumDisplay();
	// numDisplay_init (408530)
	void init(int x, int y, int aniId, int number, int minDigits);
	// numDisplay_draw (408580), numDisplay_drawWrapper (408930)
	void draw();
	void drawWrapper();
	// numDisplay_updatePositions (408610)
	void updatePositions();
	// numDisplay_updateDigits (408670)
	void updateDigits();
	// numDisplay_setDigitCount (408750)
	void setDigitCount(byte count);
	// numDisplay_bindAni (408900)
	bool bindAni(Scene *scene);
	// numDisplay_setPos (408940)
	void setPos(int x, int y);
	// numDisplay_setNumber (408960), numDisplay_setNumber2 (408A00)
	void setNumber(int number);
	void setNumber2(int number);
	// numDisplay_setMinDigits (4089A0): false when the number needs more digits
	bool setMinDigits(byte count);
	// numDisplay_isAtLeast (408A10), numDisplay_isLess (408A30)
	bool isAtLeast(int number) const;
	bool isLess(int number) const;
	// numDisplay_getNumber (408A50), numDisplay_getDigitCount (408A60), numDisplay_getPos (408AB0)
	int getNumber() const;
	byte getDigitCount() const;
	Common::Point getPos() const;
};

// the countdown timer (408AD0): the time in ms, visible and the display of the seconds
class Countdown {
public:
	int _time = 0; // +0
	int _visible = 0; // +4
	NumDisplay _display; // +8

	// countdown_ctor (408AD0)
	Countdown();
	// countdown_init (408B20)
	void init(int time, int x, int y);
	// countdown_tick (408B80): false when the time ran out
	bool tick(int ms);
	// countdown_draw (408BF0)
	void draw();
	// countdown_bindAni (408C50)
	bool bindAni(Scene *scene);
	// countdown_isFinished (408C60)
	bool isFinished() const;
	// countdown_setTime (408C70)
	void setTime(int time);
	// countdown_setPos (408C90)
	void setPos(int x, int y);
};

// ---- The blink controller, the hint, the HUD bar and the dough controller (407820 to 414950) ----

// blink_ctor (407BB0): the alpha of a picture goes up and down
class Blink : public SceneObject {
public:
	double _centre = 100.0; // +8
	double _amplitude = 24.0; // +16
	double _step = 0.8; // +24
	double _phase = 0.0; // +32
	double _jitter = 3.0; // +40
	int _period = 4; // +48: frames
	int _pictureId = 0; // +52
	Texture *_texture = nullptr; // +56

	// blink_ctor (407BB0)
	explicit Blink(int pictureId) : _pictureId(pictureId) {}
	// blink_init (407C30)
	bool init(Scene *scene) override;
	// blink_update (407CD0)
	void update(int ms) override;
};

// hint_ctor (407820): the hint button of the mini games, the pictures of the common scene
class Hint : public SceneObject {
public:
	int _x = 700; // +36
	int _y = 530; // +40
	PictureObject *_marker = nullptr; // +44
	PictureObject *_picture = nullptr; // +48

	// hint_ctor (407820): the mode 0 shows nothing, 1 to 4 the pictures 1206, 1207, 1208, 1215
	explicit Hint(int mode);
	// hint_render (407990)
	void render() override;
};

// the HUD bar (4147B0): a copy of an ani whose frame shows the value
class HudBar : public SceneObject {
public:
	AniObject *_ani = nullptr; // +8
	int _aniId = 0; // +12
	int _x = 0; // +16
	int _y = 0; // +20
	int _frame = 0; // +24

	// hudBar_ctor (4147B0)
	HudBar(int aniId, int x, int y, int frame) : _aniId(aniId), _x(x), _y(y), _frame(frame) {}
	// hudBar_dtor (4147F0)
	~HudBar() override;
	// hudBar_render (414900)
	void render() override;
	// hudBar_init (414850)
	bool init(Scene *scene) override;
	// hudBar_setValue (414940)
	void setValue(int frame);
	// hudBar_applyFrame (414950)
	void applyFrame();
};

// the dough controller (40D450): the logic variable of the dough follows the inventory
class TestoCtrl : public SceneObject {
public:
	int _state = 1; // +8

	// testoCtrl_init (40D4A0)
	bool init(Scene *scene) override;
	// testoCtrl_onFrame (40D4C0)
	void update(int ms) override;
};

// ---- Polygons, points of doubles and the vector helper (4099A0 to 40A260, 47B6E4) ----

// a point of a polygon: 12 bytes
struct PolygonPoint {
	float _x = 0.0f;
	float _y = 0.0f;
	float _z = 0.0f;
};

// a polygon of floats with the bounding box of the points in whole numbers (polygon_ctor 4099B0)
class Polygon {
public:
	Common::Array<PolygonPoint> _points; // +0 count, +4 points
	int _left = 0; // +8
	int _top = 0; // +12
	int _right = 0; // +16
	int _bottom = 0; // +20

	// polygon_ctorDefault (4099A0), polygon_ctor (4099B0)
	Polygon() {}
	explicit Polygon(int count);
	// polygon_free (409A10)
	void free();
	// polygon_assign (409A40)
	void assign(const Polygon &other);
	// polygon_isClosed (409AB0): the first and the last point are the same
	bool isClosed() const;
	// polygon_resize (409B30)
	bool resize(int count);
	// polygon_close (409BD0)
	bool close();
	// polygon_addPoint (409C10)
	bool addPoint(float x, float y, float z);
	// polygon_move (409C60)
	void move(int dx, int dy);
	// polygon_rotate (409CB0): every point round the centre
	void rotate(const Common::Point &centre, float angle);
	// polygon_containsPoint (409DC0)
	bool containsPoint(float x, float y, int z) const;
	// polygon_intersects (409EF0)
	bool intersects(const Polygon &other) const;
	// polygon_updateBBox (40A060)
	void updateBBox();
};

// a point of doubles (pointD_ctor 40A110)
struct PointD {
	double _x = 0.0; // +8
	double _y = 0.0; // +16
	double _z = 0.0; // +24

	PointD() {}
	// pointD_fromInt (40A170)
	explicit PointD(const Common::Point &point);
	// pointD_assign (40A1A0): gives a copy of the result
	PointD assign(const PointD &source);
	// pointD_toPoint (40A1F0), pointD_toPoint2 (40A260): rounded
	Common::Point toPoint() const;
	Common::Point toPoint2() const;
};

// vec2_normalize (47B6E4): out may be in
void vec2_normalize(float *out, const float *in);

} // End of namespace Dobrynya

} // End of namespace NGI

#endif

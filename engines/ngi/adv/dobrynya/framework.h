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
#include "common/scummsys.h"

#include "ngi/adv/popovich/framework.h"
#include "ngi/adv/popovich/ui.h"

// Code of dobrynya.exe; names are those of its IDB
#include "common/str.h"

// Code of dobrynya.exe; names are those of its IDB

namespace NGI {

class AniObject;
class BaseModalObject;
class CObject;
class Command;
class GameVar;
class Scene;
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

// The menus and dialogs
// menu_ctor (421450): the flag is 1 on the scenes 314 326 335 337 347 363 365
BaseModalObject *menu_ctor(int flag, int arg);
// the dialogs that game_onEndModal chains: credits_ctor (422B50), yesNoDlg_ctor (4226D0),
// options_ctor (421F50), slotScreen_ctor (421A50)
BaseModalObject *credits_ctor();
BaseModalObject *yesNoDlg_ctor(int sceneId, int yesId, int noId);
BaseModalObject *options_ctor();
BaseModalObject *slotScreen_ctor(int mode);
// modalObject_ctor (422D90), modalObject_init (422DD0): the picture of an information card
BaseModalObject *modalObject_ctor(int pictureId, int arg);
bool modalObject_init(BaseModalObject *modal);
// CObject::IsKindOf of the menu class (RuntimeClass 483280)
bool menu_isKindOf(BaseModalObject *modal);
// scene370_initScene (420200), mainmenu_drawBackground (4201D0): the scene of the main menu
void scene370_initScene();
void mainmenu_drawBackground();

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

// The settings, cheat flag and the saves glue (names of popovich/framework.h)
// dword_493C74: the cheat GUBED, read by the main menu
extern bool g_debugMenu;
// settings_setDetailLevel (403A30), settings_getDetailLevel (403A40)
void settings_setDetailLevel(int level);
int settings_getDetailLevel();
// settings_getShowSubtitles (403A50), settings_setShowSubtitles (403A60)
int settings_getShowSubtitles();
void settings_setShowSubtitles(int value);
// settings_storeToRegistry (401410)
void storeVolumeToRegistry();
// game_saveToFile (4058B0), game_loadFromFile (405960): a ScummVM slot
bool saveGame(int slot, const Common::String &description);
bool loadGame(int slot);

} // End of namespace Dobrynya

} // End of namespace NGI

#endif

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

#ifndef NGI_LUNTIK_FRAMEWORK_H
#define NGI_LUNTIK_FRAMEWORK_H

#include "common/array.h"

#include "ngi/adv/dobrynya/framework.h"

// The framework of luntik.exe (0x401000 to 0x408F80): the scene objects of the games, the book of
// the common scene, the idle hints and the hero. Names are those of its IDB

namespace NGI {

class AniObject;
class CObject;
class Command;
class PictureObject;
class Scene;
struct Entrance;
struct WinPreloadItem;

namespace Luntik {

// The scene object of luntik is the one of dobrynya (BinDiff 1.00: sceneObject_handleMessage
// 4039B0,
// sceneObject_unregister 403A90, sceneObjects_clear 401AC0, sceneObjects_render 40A560): the array
// g_sceneObjects 4871B8 and its slots 4 render, 8 init(scene), 12 handleMessage, 16 release, 24
// update(ms),
// 28 L up, 32 L down, 36 R down, 40 R up. A game derives from SceneObject or LevelObject, makes the
// objects in the init function of its scene and adds them with addSceneObject.
using Dobrynya::SceneObject;
using Dobrynya::sceneObjects;
using Dobrynya::sceneObjects_clear;
using Dobrynya::sceneObjects_render;

// the object joins the global array (ObArray_SetSize and the store of the original)
void addSceneObject(SceneObject *object);

// 487170: ANI_LUNTIK of the common scene
extern AniObject *g_heroLuntik;

// luntik_say (405630): the hero says the dialog part of the scene
void luntik_say(int aniId, int talkId);

// levelIndexForScene (403CA0): the bit of the level in the mask, -1 for the other scenes
int levelIndexForScene(Scene *scene);
// game_postLooseInGame (403C30): MSG_LOOSE_IN_GAME
void game_postLooseInGame();

// The base of the ten mini games (vtable 477614), size 32 with the base
class LevelObject : public SceneObject {
public:
	// LevelObject_ctor (403B00)
	explicit LevelObject(Scene *scene);

	// slot 11 (+44, default 403B60): the idle hints may speak
	virtual bool canIdleHint() { return true; }
	// slot 12 (+48, default 403B70): the dialog part of a hint with the id -1
	virtual int hintId() { return 0; }

	// LevelObject_registerAnswer (403BB0)
	void registerAnswer(bool right);
	// LevelObject_isLevelDone (403BE0)
	bool isLevelDone() const;
	// LevelObject_needsHelp (403C00): three wrong in a row or five wrong
	bool needsHelp() const;

	int _rightAnswers = 0; // +12
	int _wrongInRow = 0; // +20
	int _wrongTotal = 0; // +24
	int _levelIndex = 0; // +28
};

// The bar of the right answers (vtable 47766C, 32 bytes): a copy of an ani of the scene, its frame
// is the value
class HudBar : public SceneObject {
public:
	// hudBar_ctor (403D90)
	HudBar(int aniId, int x, int y, int frame) : _aniId(aniId), _x(x), _y(y), _frame(frame) {}
	// hudBar_dtor (403DD0)
	~HudBar() override {}

	// hudBar_init (403DE0)
	bool init(Scene *scene) override;
	// hudBar_setZ (403EA0), setPos (403EB0), setValue (403ED0), hide (403EE0), show (403F10)
	void setZ(int z);
	void setPos(int x, int y);
	void setValue(int frame);
	void hide();
	void show();
	// hudBar_applyFrame (403F60)
	void applyFrame();

	AniObject *_ani = nullptr; // +8
	int _aniId = 0; // +12
	int _x = 0; // +16
	int _y = 0; // +20
	int _frame = 0; // +24
};

// The items of the book and the buttons of the dialogs (vtable 477730, 40 bytes)
class UiSprite : public SceneObject {
public:
	// UiSprite_ctor (404AC0)
	UiSprite(int id, bool isAni) : _id(id), _isAni(isAni) {}

	// UiSprite_init (404B30)
	bool init(Scene *scene) override;
	// UiSprite_setPos (404C90), setZ (404CE0), getPos (404DA0), isUnderCursor (404D20), show
	// (404DF0), hide (404E30)
	void setPos(int x, int y);
	void setZ(int z);
	Common::Point getPos() const;
	bool isUnderCursor() const;
	void show();
	void hide();

	int _id = 0; // +8: the picture or the ani of the scene (or of SC_COMMON)
	int _flags = 1; // +12: 1 enabled, 2 hovered
	PictureObject *_picture = nullptr; // +16
	bool _isAni = false; // +20
	AniObject *_ani = nullptr; // +24
	int _x = 0; // +28
	int _y = 0; // +32
	int _z = 0; // +36
};

// A picture that sends a command when the cursor leaves it (vtable 477704)
class UiHoverSprite : public UiSprite {
public:
	// UiHoverSprite_ctor (404990)
	UiHoverSprite(int id, bool isAni, Command *command) : UiSprite(id, isAni), _command(command) {}

	// UiHoverSprite_dtor (4049E0): the command is deleted
	~UiHoverSprite() override;

	// UiHoverSprite_update (404A40)
	void update(int elapsed) override;

	Command *_command; // +40
};

// A button of the book: lit while the cursor is on it, the hero says the help phrase after 1200 ms
// (vtable 47775C)
class UiButton : public UiSprite {
public:
	// UiButton_ctor (404E80)
	UiButton(int id, bool isAni, Command *command, int helpTalk, int sound) : UiSprite(id, isAni), _command(command), _helpTalk(helpTalk), _sound(sound) {}

	// UiButton_dtor (404EC0): the command is deleted
	~UiButton() override;

	// UiButton_init (404F10), UiButton_update (404FB0), UiButton_onLeftDown (4050A0)
	bool init(Scene *scene) override;
	void update(int elapsed) override;
	void onLeftDown() override;

	Command *_command; // +40
	int _helpTalk; // +44: the dialog part of SC_COMMON
	int _timer = 0; // +48
	int _armed = 0; // +52
	int _sound; // +56
};

// The sliding panel of the book (vtable 4776C4, 44 bytes): offset 200 is the hidden place
class UiFloat : public SceneObject {
public:
	enum State {
		kHidden = 1,
		kSlidingIn = 2,
		kShown = 4,
		kSlidingOut = 8
	};

	// UiFloat_ctor (404470)
	explicit UiFloat(int offset) : _travel(offset), _offset(offset) {}

	// UiFloat_addItem (404550): the item is in the array of the panel and in the global one
	void addItem(UiSprite *item);
	// UiFloat_handleMessage (404840), UiFloat_update (404750)
	bool handleMessage(Command *cmd) override;
	void update(int elapsed) override;

	Common::Array<UiSprite *> _items; // +8
	int _state = kHidden; // +28
	float _speed = 0.3f; // +32 pixels per ms
	int _travel; // +36
	int _offset; // +40

private:
	void moveItems(int delta);
};

// The hints of the hero when the child does nothing (vtable 477788, 40 bytes)
class IdleHints : public SceneObject {
public:
	struct Hint {
		int _delay; // ms
		int _talkId; // the dialog part, -1 asks the level object
	};

	// IdleHints_ctor (405700)
	explicit IdleHints(LevelObject *level) : _level(level) {}

	// IdleHints_init (405790), IdleHints_update (4058D0)
	bool init(Scene *scene) override;
	void update(int elapsed) override;
	// IdleHints_canSpeak (405880)
	bool canSpeak() const;

	Common::Array<Hint> _hints; // +8
	int _timer = 0; // +28
	int _index = 0; // +32
	LevelObject *_level; // +36
};

// idleHints_createLevel (405950): the hints of a mini game, four of 15000 ms
void idleHints_createLevel(Scene *scene, LevelObject *level);
// idleHints_createHub (405A80): the hints of a playroom, three of 10000 ms
void idleHints_createHub();

// book_create (4050E0): the show button and the panel of every scene
void book_create();

// The start and the scene switch (401000 to 402B00)
// loadGam (401D00) and the start of WinMain; boot: --boot-param scene
bool load(int boot);
// game_newGame (401EE0): the state of a new game, then the first playroom
bool game_newGame();
// game_free (401FF0)
void GameLoader_freeMem();
// doSetScene (4021C0), preloadCallback (4028F0), scene_preloadMovements (402130),
// preload_unloadUnused (4020D0)
bool doSetScene(const Entrance &entrance);
bool preloadCallback(WinPreloadItem &pre, int percent);
void scene_preloadMovements(int sceneId);
void preload_unloadUnused();
// the entrance of --boot-param: boot_entrance of the target when given, else the default
int bootEntrance(int boot, int defaultEntrance);

// game_cursorCallback (401110), updateCursorCommon (403240), game_messageHandler (4016B0)
int game_cursorCallback(int *cursor, int objectId, CObject *arg3);
void updateCursorCommon();
int game_messageHandler(Command *cmd);
// cheat_typeKey (401410) and the switch of its word GUBED: ESC opens the book (g_escOpensBook
// 4841F0)
void cheat_typeKey(char key);
// sc10 messageHandler: nullsub_2 (40B940)
int common_returnFalse(Command *cmd);

} // End of namespace Luntik

} // End of namespace NGI

#endif

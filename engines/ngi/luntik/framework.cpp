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

#include "common/textconsole.h"

#include "ngi/ngi.h"
#include "ngi/dialogcontroller.h"
#include "ngi/gameloader.h"
#include "ngi/gfx.h"
#include "ngi/messages.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/popovich/framework.h"
#include "ngi/luntik/framework.h"
#include "ngi/luntik/ids.h"
#include "ngi/luntik/dialogs.h"
#include "ngi/luntik/settings.h"

namespace NGI {

namespace Luntik {

AniObject *g_heroLuntik = nullptr;

namespace {

enum {
	kIdleMovement1 = 5017,
	kIdleMovement2 = 5019,
	kIdleMovement3 = 5020
};

// the dialog controller of the scene on the screen
DialogController *currentDialogs() {
	Scene *scene = g_ngi->_currentScene;

	return scene ? scene->_dialogs : nullptr;
}

// the controller of the common scene, the hints and buttons copy their parts from it
DialogController *commonDialogs() {
	Scene *common = g_ngi->findScene(SC_COMMON);

	return common ? common->_dialogs : nullptr;
}

// the part of the common scene that the scene lacks is copied into the scene (CDialogPart_copyCtor
// 425E60)
void copyCommonPart(Scene *scene, int talkId) {
	DialogController *common = commonDialogs();
	DialogPart *part = common ? common->getPart(talkId) : nullptr;

	// guard: the original copies the part without a test, and a scene without dialogs
	if (part && scene->_dialogs)
		scene->_dialogs->addPart(new DialogPart(part));
}

Command *messageCommand(int message) {
	Command *cmd = new Command();

	cmd->_cmd = kCmdMessage;
	cmd->_messageNum = message;

	return cmd;
}

} // End of anonymous namespace

// ObArray_SetSize and the store of the original
void addSceneObject(SceneObject *object) {
	sceneObjects().push_back(object);
}

// luntik_say (405630): the talk stops, the hero is set to its statics, the part is said by the
// command 11
void luntik_say(int aniId, int talkId) {
	Scene *scene = g_ngi->_currentScene;

	if (scene && scene->_dialogs)
		scene->_dialogs->stopTalk(0);

	AniObject *ani = scene ? scene->findAniObjectById(aniId, -1) : nullptr;

	if (ani && ani->getStaticsId())
		ani->setStatic(ani->getStaticsId() & 0xFFFF);

	Command *say = new Command();

	say->_cmd = kCmdUnused11;
	say->_parentId = aniId;
	say->_messageNum = talkId;
	say->_wait = 1;
	say->_excFlags |= 2;
	say->sendMessage();
}

// levelIndexForScene (403CA0)
int levelIndexForScene(Scene *scene) {
	switch (static_cast<uint16>(scene->_sceneId)) {
	case 311:
		return 0;
	case 312:
		return 1;
	case 321:
		return 2;
	case 322:
		return 3;
	case 331:
		return 4;
	case 332:
		return 5;
	case 341:
		return 6;
	case 342:
		return 7;
	case 351:
		return 8;
	case 352:
		return 9;
	default:
		return -1;
	}
}

// game_postLooseInGame (403C30)
void game_postLooseInGame() {
	Command *cmd = messageCommand(MSG_LOOSE_IN_GAME);

	cmd->_excFlags |= 2;
	cmd->postMessage();
}

// LevelObject_ctor (403B00)
LevelObject::LevelObject(Scene *scene) {
	_levelIndex = levelIndexForScene(scene);
}

// LevelObject_registerAnswer (403BB0)
void LevelObject::registerAnswer(bool right) {
	if (right) {
		_rightAnswers++;
		_wrongInRow = 0;
	} else {
		_wrongInRow++;
		_wrongTotal++;
	}
}

// LevelObject_isLevelDone (403BE0): the bit 2^index of the mask
bool LevelObject::isLevelDone() const {
	return _levelIndex >= 0 && (g_levelFlags & (1u << _levelIndex)) != 0;
}

// LevelObject_needsHelp (403C00)
bool LevelObject::needsHelp() const {
	if (isLevelDone())
		return false;

	return _wrongInRow >= 3 || _wrongTotal >= 5;
}

// hudBar_init (403DE0): the ani of the scene or of the common scene is copied into the scene
bool HudBar::init(Scene *scene) {
	AniObject *ani = scene->findAniObjectById(_aniId, -1);

	if (!ani) {
		Scene *common = g_ngi->findScene(SC_COMMON);

		// guard: the original does not test the scene
		if (common)
			ani = common->findAniObjectById(_aniId, -1);
	}

	if (ani) {
		_ani = new AniObject(ani);
		scene->addStaticAni(_ani, true);
	}

	applyFrame();

	return true;
}

// hudBar_setZ (403EA0)
void HudBar::setZ(int z) {
	// guard: the original writes through the ani without a test
	if (_ani)
		_ani->_z = z;
}

// hudBar_setPos (403EB0)
void HudBar::setPos(int x, int y) {
	_x = x;
	_y = y;

	// guard: the original calls the ani without a test
	if (_ani)
		_ani->setPos(x, y);
}

// hudBar_setValue (403ED0)
void HudBar::setValue(int frame) {
	_frame = frame;
	applyFrame();
}

// hudBar_hide (403EE0): the ani goes to the statics at the end of its movement and is hidden
void HudBar::hide() {
	// guard: the original reads the ani without a test
	if (!_ani)
		return;

	Movement *movement = _ani->currMovement();

	if (movement && movement->_prevStatic)
		_ani->setStatic(movement->_prevStatic->_id & 0xFFFF);

	_ani->hide();
}

// hudBar_show (403F10)
void HudBar::show() {
	// guard: the original reads the ani without a test
	if (!_ani)
		return;

	const Common::Rect &rc = g_ngi->_sceneRect;
	Movement *movement = _ani->currMovement();

	if (movement)
		_ani->show1(rc.left + _x, rc.top + _y, static_cast<uint16>(movement->_id), 0);
	else
		applyFrame();
}

// hudBar_applyFrame (403F60)
void HudBar::applyFrame() {
	if (!_ani)
		return;

	if (_ani->currMovement()) {
		_ani->currMovement()->setCurFrame(_frame);
		return;
	}

	Movement *movement = _ani->getMovementByIndex(1);

	if (!movement)
		return;

	const Common::Rect &rc = g_ngi->_sceneRect;
	const int movementId = static_cast<uint16>(movement->_id);

	_ani->show1(rc.left + _x, rc.top + _y, movementId, 0);
	_ani->startMovement(movementId, g_ngi->_globalMessageQueueList->compact(), -1);

	// guard: the original sets the frame without a test
	if (_ani->currMovement())
		_ani->currMovement()->setCurFrame(_frame);

	_ani->setFlags(_ani->_flags & 0xFFFE);
}

// UiSprite_init (404B30): the picture or ani of the scene, else a copy of the one of SC_COMMON
bool UiSprite::init(Scene *scene) {
	Scene *common = g_ngi->findScene(SC_COMMON);

	if (_isAni) {
		_ani = scene->findAniObjectById(_id, -1);

		if (!_ani) {
			AniObject *source = common ? common->findAniObjectById(_id, -1) : nullptr;

			// guard: the original copies the ani of the common scene without a test
			if (source) {
				_ani = new AniObject(source);
				scene->addStaticAni(_ani, true);

				Movement *movement = _ani->getMovementByIndex(1);

				if (movement)
					_ani->show1(_x, _y, static_cast<uint16>(movement->_id), 0);
			}
		}
	} else {
		_picture = scene->findPictureObjectById(_id, 0);

		if (!_picture) {
			PictureObject *source = common ? common->findPictureObjectById(_id, 0) : nullptr;

			if (source) {
				_picture = new PictureObject(source);
				scene->Background::addPicture(_picture);
			}
		}
	}

	show();

	return true;
}

// UiSprite_setPos (404C90)
void UiSprite::setPos(int x, int y) {
	if (_isAni) {
		if (_ani) {
			_ani->setPos(x, y);
			return;
		}
	} else if (_picture) {
		_picture->setPos(x, y);
		return;
	}

	_x = x;
	_y = y;
}

// UiSprite_setZ (404CE0)
void UiSprite::setZ(int z) {
	if (_isAni) {
		if (_ani) {
			_ani->_z = z;
			return;
		}
	} else if (_picture) {
		_picture->_z = z;
		return;
	}

	_z = z;
}

// UiSprite_getPos (404DA0)
Common::Point UiSprite::getPos() const {
	if (_isAni) {
		if (_ani)
			return _ani->getPos();
	} else if (_picture) {
		return Common::Point(_picture->pivotX(), _picture->pivotY());
	}

	return Common::Point();
}

// UiSprite_isUnderCursor (404D20): the object at the cursor is the sprite
bool UiSprite::isUnderCursor() const {
	Scene *scene = g_ngi->_currentScene;

	if (!scene)
		return false;

	const int x = g_ngi->_mouseVirtX;
	const int y = g_ngi->_mouseVirtY;

	if (_isAni)
		return _ani == scene->findAniObjectAtPos(x, y);

	return _picture == scene->findPictureObjectAtPos(x, y);
}

// UiSprite_show (404DF0)
void UiSprite::show() {
	if (_isAni) {
		if (_ani) {
			_ani->setFlags(_ani->_flags | 4);
			_ani->_z = _z;
		}
	} else if (_picture) {
		_picture->_flags |= 4;
	}
}

// UiSprite_hide (404E30)
void UiSprite::hide() {
	if (_isAni) {
		if (_ani)
			_ani->hide();
	} else if (_picture) {
		_picture->_flags &= ~4;
	}
}

// UiHoverSprite_dtor (4049E0)
UiHoverSprite::~UiHoverSprite() {
	delete _command;
}

// UiHoverSprite_update (404A40): the command goes when the cursor leaves the picture
void UiHoverSprite::update(int elapsed) {
	// guard: the original asks the picture without a test
	if (!(_flags & 1) || !_picture)
		return;

	if (_flags & 2) {
		if (!_picture->hit(g_ngi->_mouseScreenPos.x, g_ngi->_mouseScreenPos.y)) {
			_flags &= ~2;
			_command->postMessage();
		}
	} else if (_picture->hit(g_ngi->_mouseVirtX, g_ngi->_mouseVirtY)) {
		_flags |= 2;
	}
}

// UiButton_dtor (404EC0)
UiButton::~UiButton() {
	delete _command;
}

// UiButton_init (404F10): the help phrase of the button is copied from the common scene
bool UiButton::init(Scene *scene) {
	UiSprite::init(scene);

	if (_helpTalk)
		copyCommonPart(scene, _helpTalk);

	return true;
}

// UiButton_update (404FB0): lit while the cursor is on it, the hero says the help after 1200 ms
void UiButton::update(int elapsed) {
	if (!(_flags & 1))
		return;

	if (_flags & 2) {
		if (isUnderCursor()) {
			if (_armed) {
				DialogController *dialogs = currentDialogs();

				if (!dialogs || !dialogs->isTalking(0))
					_timer -= elapsed;

				if (_timer <= 0) {
					_armed = 0;
					_timer = 0;

					if (dialogs)
						dialogs->stopTalk(0);

					luntik_say(ANI_LUNTIK, _helpTalk);
				}
			}
		} else {
			hide();
			_flags &= ~2;
		}
	} else {
		show();

		if (isUnderCursor()) {
			Popovich::sound_playById(_sound, 0, 0, -1);

			if (_helpTalk) {
				_armed = 1;
				_timer = 1200;
			}

			_flags |= 2;
		}
	}
}

// UiButton_onLeftDown (4050A0)
void UiButton::onLeftDown() {
	if (!(_flags & 2) || !_command || !isUnderCursor())
		return;

	DialogController *dialogs = currentDialogs();

	if (dialogs)
		dialogs->stopTalk(0);

	_command->postMessage();
}

// UiFloat_addItem (404550)
void UiFloat::addItem(UiSprite *item) {
	_items.push_back(item);
	addSceneObject(item);
}

// UiFloat_moveItems (404700)
void UiFloat::moveItems(int delta) {
	for (uint i = 0; i < _items.size(); i++) {
		const Common::Point pos = _items[i]->getPos();

		_items[i]->setPos(pos.x, delta + pos.y);
	}
}

// UiFloat_handleMessage (404840): show 6897, hide 6898, reset 6911 (toggle), enter menu 6914
bool UiFloat::handleMessage(Command *cmd) {
	switch (cmd->_messageNum) {
	case MSG_UIFLOAT_SHOW:
		_state = kSlidingIn;
		return true;
	case MSG_UIFLOAT_HIDE:
		_state = kSlidingOut;
		return true;
	case MSG_UIFLOAT_RESET:
		// UiFloat_toggle (404810)
		if (_state == kSlidingIn || _state == kShown)
			_state = kSlidingOut;
		else if (_state == kSlidingOut || _state == kHidden)
			_state = kSlidingIn;

		return true;
	case MSG_ENTERMENU:
		game_enterMenu(static_cast<uint16>(cmd->_parentId));
		return true;
	default:
		return SceneObject::handleMessage(cmd);
	}
}

// UiFloat_update (404750): the panel slides at 0.3 pixels per ms
void UiFloat::update(int elapsed) {
	int delta;

	if (_state == kSlidingIn) {
		delta = static_cast<int>(-(elapsed * static_cast<double>(_speed)));

		if (_offset + delta <= 0) {
			delta = -_offset;
			_state = kShown;
		}
	} else if (_state == kSlidingOut) {
		delta = static_cast<int>(elapsed * static_cast<double>(_speed));

		if (_offset + delta >= _travel) {
			_state = kHidden;
			delta = _travel - _offset;
		}
	} else {
		return;
	}

	moveItems(delta);
	_offset += delta;
}

// IdleHints_init (405790): the dialog parts of the hints that the scene lacks come from SC_COMMON
bool IdleHints::init(Scene *scene) {
	for (uint i = 0; i < _hints.size(); i++) {
		const int talkId = _hints[i]._talkId;

		if (talkId != -1 && scene->_dialogs && !scene->_dialogs->getPart(talkId))
			copyCommonPart(scene, talkId);
	}

	return true;
}

// IdleHints_canSpeak (405880): the level agrees, the hero is idle and nobody talks
bool IdleHints::canSpeak() const {
	if (_level && !_level->canIdleHint())
		return false;

	DialogController *dialogs = currentDialogs();
	const bool talking = dialogs && dialogs->isTalking(0);
	// guard: the original reads the hero without a test
	Movement *movement = g_heroLuntik ? g_heroLuntik->currMovement() : nullptr;

	if (!movement)
		return !talking;

	const int id = static_cast<uint16>(movement->_id);

	return (id == kIdleMovement1 || id == kIdleMovement2 || id == kIdleMovement3) && !talking;
}

// IdleHints_update (4058D0)
void IdleHints::update(int elapsed) {
	if (!canSpeak()) {
		_timer = 0;
		return;
	}

	_timer += elapsed;

	// guard: the original reads the hint without a test of the size
	if (_hints.empty() || _timer <= _hints[_index]._delay)
		return;

	int talkId = _hints[_index]._talkId;

	if (_level && talkId == -1)
		talkId = _level->hintId();

	luntik_say(ANI_LUNTIK, talkId);

	_timer = 0;
	_index++;

	if (_index > static_cast<int>(_hints.size()) - 1)
		_index = 0;
}

// idleHints_createLevel (405950): the parts 1 and 2 of the scene and the end of the level talk
void idleHints_createLevel(Scene *scene, LevelObject *level) {
	IdleHints *hints = new IdleHints(level);
	DialogController *dialogs = scene->_dialogs;
	// guard: the original reads the parts of the scene without a test
	DialogPart *first = dialogs ? dialogs->getPartByIndex(1) : nullptr;
	DialogPart *second = dialogs ? dialogs->getPartByIndex(2) : nullptr;
	int talkId = first ? first->_id : 0;
	const int sceneId = static_cast<uint16>(scene->_sceneId);

	// 342 and 351 ask the level object
	if (sceneId == 342 || sceneId == 351)
		talkId = -1;

	IdleHints::Hint hint;

	hint._delay = 15000;
	hint._talkId = talkId;
	hints->_hints.push_back(hint);
	hints->_hints.push_back(hint);

	hint._talkId = second ? second->_id : 0;
	hints->_hints.push_back(hint);

	hint._talkId = TK_CMN_LUN_007;
	hints->_hints.push_back(hint);

	addSceneObject(hints);
}

// idleHints_createHub (405A80): TK_CMN_LUN_008 twice, then TK_CMN_LUN_007
void idleHints_createHub() {
	IdleHints *hints = new IdleHints(nullptr);
	IdleHints::Hint hint;

	hint._delay = 10000;
	hint._talkId = TK_CMN_LUN_008;
	hints->_hints.push_back(hint);
	hints->_hints.push_back(hint);

	hint._talkId = TK_CMN_LUN_007;
	hints->_hints.push_back(hint);

	addSceneObject(hints);
}

// book_create (4050E0): the show button, the panel and its six items
void book_create() {
	Command *show = messageCommand(MSG_UIFLOAT_RESET);
	UiButton *showButton = new UiButton(ANI_FLT_SHOWBTN, true, show, 0, SND_00_042);

	showButton->setPos(375, 740);
	showButton->setZ(-310);
	addSceneObject(showButton);

	UiFloat *panel = new UiFloat(200);

	panel->addItem(new UiHoverSprite(PIC_FLT_BGR, false, messageCommand(MSG_UIFLOAT_HIDE)));
	panel->addItem(new UiButton(PIC_FLT_HELP, false, messageCommand(MSG_HELP_TALK), TK_CMN_LUN_002, SND_00_042));

	Command *changePlayer = messageCommand(MSG_ENTERMENU);

	changePlayer->_parentId = SC_CHANGEPLAYER;
	panel->addItem(new UiButton(PIC_FLT_CHANGEPLAYER, false, changePlayer, TK_CMN_LUN_003, SND_00_042));

	Command *album = messageCommand(MSG_ENTERMENU);

	album->_parentId = SC_ALBUM;
	panel->addItem(new UiButton(PIC_FLT_ALBUM, false, album, TK_CMN_LUN_004, SND_00_042));
	panel->addItem(new UiButton(PIC_FLT_OUT, false, messageCommand(MSG_GOTO_PLAYROOM), TK_CMN_LUN_005, SND_00_042));

	Command *credits = messageCommand(MSG_ENTERMENU);

	credits->_parentId = SC_CREDITS;
	panel->addItem(new UiButton(PIC_FLT_CREDITS, false, credits, TK_CMN_LUN_006, SND_00_042));

	addSceneObject(panel);
}

} // End of namespace Luntik

} // End of namespace NGI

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

#include "ngi/ngi.h"
#include "ngi/gameloader.h"
#include "ngi/inventory.h"
#include "ngi/messages.h"
#include "ngi/modal.h"
#include "ngi/motion.h"
#include "ngi/objects.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/popovich/popovich.h"
#include "ngi/adv/popovich/framework.h"
#include "ngi/adv/popovich/sound.h"

namespace NGI {

namespace Popovich {

namespace {

enum {
	SC_COMMON = 310,
	SC_15 = 5125,
	SC_17 = 5260,
	SC_23 = 565,
	SC_41 = 5093,
	SC_61 = 1456,
	SC_68 = 5882,
	SC_14 = 6699,
	SC_21 = 383,
	SC_CREDITS = 2463,
	ANI_ALESHA = 317,
	ANI_TIHON = 400,
	ANI_HORSE = 1676,
	ST_AL_E = 347,
	PIC_HINT_BUTTON = 2490,
	PIC_HINT_BUTTONS = 2491,
	SND_CMN_INV_JOIN = 2519,
	MSG_SHOW_VIDEO = 2507,
	QU_SC14_FROM_SC15 = 5244,
	QU_SC21_ENTER = 398,
	QU_SC61_HORSE_END = 1459,
	QU_SC41_HORSE_END = 5096
};

// The rectangle of the cells that Tihon blocks (47D310, 47D314, 47D308, 47D30C)
struct CellRect {
	int _left = 0;
	int _top = 0;
	int _right = 0;
	int _bottom = 0;
};

CellRect g_blockedCells;

}

Tihon *g_tihon = nullptr;
Horse *g_horse = nullptr;
HintButton *g_hintButton = nullptr;

// ---- inventory_joinItems (404B60) ----

void inventory_joinItems(int a, int b, int c) {
	Inventory2 *inventory = getGameLoaderInventory();

	inventory->removeItem(a, 1);
	inventory->removeItem(b, 1);
	inventory->addItem(c, 1);
	inventory->recalcItemPos();

	PSound *sound = sound_findById(SND_CMN_INV_JOIN);

	if (sound)
		sound->play(0, 0, -1);
}

// ---- Tihon (405750 to 406030) ----

// tihon_ctor (405750)
void tihon_ctor(Tihon *tihon) {
	*tihon = Tihon();
}

// tihon_dtor (4057A0)
void tihon_dtor(Tihon *tihon) {
	tihon->_spots.clear();
}

// tihon_loadScenePositions (405810): the USERDATA children of the scene
void tihon_loadScenePositions(Tihon *tihon, int sceneId) {
	tihon->_spots.clear();
	tihon->_idleTicks = 0;

	GameVar *userData = GameLoader_getUserDataVar();

	if (userData) {
		for (GameVar *spot = userData->_subVars; spot; spot = spot->_nextVarObj) {
			if (sceneId != spot->getAttrAsInt("nIdScene"))
				continue;

			TihonSpot item;

			item._x = spot->getAttrAsInt("x");
			item._y = spot->getAttrAsInt("y");
			item._staticsId = static_cast<int16>(spot->getAttrAsInt("nIdStatics"));
			tihon->_spots.push_back(item);
		}
	}

	tihon->_targetX = 0;
	tihon->_flag72 = 0;
	tihon->_flag76 = 0;
	tihon->_targetY = 0;
}

// tihon_clearPositions (4058F0)
void tihon_clearPositions(Tihon *tihon) {
	tihon->_spots.clear();
	tihon->_targetX = 0;
	tihon->_walking = 0;
	tihon->_targetY = 0;
	tihon->_flag72 = 0;
	tihon->_flag76 = 0;
}

// tihon_setCellGrid (405920)
void tihon_setCellGrid(Tihon *tihon, MctlGrid *grid) {
	tihon->_cellGrid = grid;
}

// tihon_setMotion (405930)
void tihon_setMotion(Tihon *tihon, MotionController *motion) {
	tihon->_motion = motion;
}

// tihon_update (405940): per frame
void tihon_update(Tihon *tihon) {
	tihon->_aleshaX = g_alesha->pivotX();
	tihon->_aleshaY = g_alesha->pivotY();
	tihon->_tihonX = g_tihonAni->pivotX();
	tihon->_tihonY = g_tihonAni->pivotY();

	tihon_updateBlockedCells(g_tihonAni, tihon->_cellGrid);
	tihon_fixZ();
	tihon_tickWander(tihon);

	if (tihon->_spots.size() > 1 && (g_tihonAni->_flags & 4)) {
		tihon_decideWander(tihon);
		tihon_retarget(tihon);
	} else if (tihon->_idleTicks) {
		tihon->_idleTicks--;
	} else {
		tihon->_idleTicks = 0;
	}
}

// tihon_updateBlockedCells (4059D0): the cells at the feet of Tihon are 2 while he stands
void tihon_updateBlockedCells(AniObject *ani, MctlGrid *grid) {
	if (!grid)
		return;

	const int posX = ani->pivotX();
	const int posY = ani->pivotY();

	if (!posX && !posY)
		return;

	MessageQueue *queue = ani->getMessageQueue();

	if (!queue) {
		if (ani->currMovement())
			return;

		const Common::Point someXY = ani->getSomeXY();
		int x = someXY.x + posX;
		const int y = someXY.y + posY;
		int left = x - static_cast<int>(ani->getFullSize().x);
		const Common::Point size = grid->getSizePx();

		if (left < 0)
			left = 0;

		if (y > size.y) {
			x = size.y;
			left = size.y;
		}

		if (x > size.x)
			x = size.x;

		const Common::Point first = grid->pointToCell(left, y);

		g_blockedCells._left = first.x;
		g_blockedCells._top = first.y - 2;

		const Common::Point last = grid->pointToCell(x, y);

		g_blockedCells._right = last.x;
		g_blockedCells._bottom = last.y;

		for (int cx = g_blockedCells._left; cx <= g_blockedCells._right; cx++) {
			for (int cy = g_blockedCells._top; cy <= g_blockedCells._bottom; cy++) {
				if (!grid->getCell(cx, cy))
					grid->setCell(cx, cy, 2);
			}
		}

		return;
	}

	Command *cmd = queue->getCommandByIndex(0);

	if (cmd && cmd->_cmd == kCmdStartSliding) {
		for (int cx = g_blockedCells._left; cx <= g_blockedCells._right; cx++) {
			for (int cy = g_blockedCells._top; cy <= g_blockedCells._bottom; cy++) {
				if (grid->getCell(cx, cy) == 2)
					grid->setCell(cx, cy, 0);
			}
		}
	}
}

// tihon_fixZ (405B90): Tihon is in front of Alesha or behind him by their y
void tihon_fixZ() {
	const int tihonZ = static_cast<int>(g_tihonAni->_z);
	const int aleshaZ = static_cast<int>(g_alesha->_z);
	const int tihonY = g_tihonAni->pivotY() + g_tihonAni->getSomeXY().y;
	const int aleshaY = g_alesha->pivotY() + g_alesha->getSomeXY().y;
	int result;

	if (tihonY > aleshaY && tihonZ >= aleshaZ)
		result = aleshaZ - 5;
	else if (tihonY < aleshaY && tihonZ <= aleshaZ)
		result = aleshaZ + 2;
	else
		return;

	if (result <= 0)
		result = -5;

	g_tihonAni->_z = result;
}

// tihon_isFarFromTargetAndHero (405C10)
bool tihon_isFarFromTargetAndHero(Tihon *tihon, int x, int y) {
	if (!(g_alesha->_flags & 4))
		return true;

	if (!tihon_isOutsideBox(tihon, x, y, tihon->_aleshaX, tihon->_aleshaY))
		return false;

	return tihon_isOutsideBox(tihon, x, y, g_ngi->_msgX, g_ngi->_msgY - heroYOffset);
}

// tihon_tickWander (405C70)
void tihon_tickWander(Tihon *tihon) {
	if (tihon->_walking) {
		if (g_tihonAni->_messageQueueId <= 0 && tihon->_tihonX == tihon->_targetX && tihon->_tihonY == tihon->_targetY)
			tihon->_walking = 0;
	}

	if (!tihon->_walking)
		tihon->_idleTicks++;
}

// tihon_pickRandomSpot (405CB0)
void tihon_pickRandomSpot(Tihon *tihon) {
	// guard: the original divides by the number of spots
	if (tihon->_spots.empty())
		return;

	const TihonSpot &spot = tihon->_spots[g_ngi->_rnd.getRandomNumber(32767) % tihon->_spots.size()];

	if (tihon->_tihonX == spot._x && tihon->_tihonY == spot._y)
		return;

	const Common::Rect &rc = g_ngi->_sceneRect;

	if (tihon->_flag72 || (spot._x > rc.left && spot._x < rc.right && spot._y > rc.top && spot._y < rc.bottom)) {
		if (tihon_isFarFromTargetAndHero(tihon, spot._x, spot._y)) {
			tihon->_targetX = spot._x;
			tihon->_targetY = spot._y;
			tihon_startWalk(tihon, spot._x, spot._y, spot._staticsId, nullptr, nullptr);
		}
	}
}

// tihon_retarget (405D40): when the target is no longer valid, Tihon stops and picks another spot
void tihon_retarget(Tihon *tihon) {
	if (tihon_isFarFromTargetAndHero(tihon, tihon->_targetX, tihon->_targetY))
		return;

	g_tihonAni->stopQueue();
	tihon->_tihonX = tihon->_targetX;
	tihon->_idleTicks = tihon->_idleLimit;
	tihon->_tihonY = tihon->_targetY;

	// guard: the original divides by the number of spots
	if (tihon->_spots.empty())
		return;

	const TihonSpot &spot = tihon->_spots[g_ngi->_rnd.getRandomNumber(32767) % tihon->_spots.size()];

	if (tihon->_tihonX != spot._x || tihon->_tihonY != spot._y) {
		if (tihon_isFarFromTargetAndHero(tihon, spot._x, spot._y)) {
			tihon->_targetX = spot._x;
			tihon->_targetY = spot._y;
			tihon_startWalk(tihon, spot._x, spot._y, spot._staticsId, nullptr, nullptr);
		}
	}
}

// tihon_isOutsideBox (405DD0)
bool tihon_isOutsideBox(Tihon *tihon, int x, int y, int boxX, int boxY) {
	if (x < boxX - tihon->_tolX || y < boxY - tihon->_tolY || x > boxX + tihon->_tolX || y > boxY + tihon->_tolY)
		return true;

	tihon->_idleTicks = 0;
	return false;
}

// tihon_canWander (405E30)
bool tihon_canWander(Tihon *tihon) {
	if (g_tihonAni->_flags & 0x100)
		tihon->_idleTicks = 0;

	if (!tihon->_motion)
		return false;

	if (g_tihonAni->currMovement() || (g_tihonAni->_flags & 0x100) || g_tihonAni->_messageQueueId > 0 || tihon_isScrollObject())
		return false;

	MessageQueue *queue = g_alesha->getMessageQueue();

	if (!queue || !queue->getCount())
		return true;

	Command *last = queue->getCommandByIndex(queue->getCount() - 1);

	return last->_cmd != kCmdObjectInteraction || last->_x != ANI_TIHON || last->_y != 0;
}

// tihon_decideWander (405EE0)
void tihon_decideWander(Tihon *tihon) {
	const Common::Rect &rc = g_ngi->_sceneRect;

	if (tihon->_flag76 && !tihon->_walking) {
		if (rc.left > tihon->_tihonX || rc.right < tihon->_tihonX) {
			tihon_pickRandomSpot(tihon);
			return;
		}
	}

	if (g_ngi->_rnd.getRandomNumber(32767) % 24) {
		if (tihon_canWander(tihon) && tihon->_idleLimit < tihon->_idleTicks)
			tihon_pickRandomSpot(tihon);
	}
}

// tihon_startWalk (405F40): the walk of Tihon to a point, the commands are put in the queue
void tihon_startWalk(Tihon *tihon, int x, int y, int staticsId, Command *first, Command *last) {
	tihon->_idleTicks = 0;

	MessageQueue *queue = tihon->_motion->makeQueue(g_tihonAni, x, y + heroYOffset, 1, staticsId);

	if (!queue)
		return;

	if (first)
		queue->addCommandToFront(first);

	if (last)
		queue->addCommandToEnd(last);

	if (queue->run(g_tihonAni))
		tihon->_walking = 1;
	else
		delete queue;
}

// tihon_getSpotForStatic (405FD0): (-1, -1) for none
Common::Point tihon_getSpotForStatic(Tihon *tihon, int16 staticsId) {
	Common::Point result(-1, -1);

	for (uint i = 0; i < tihon->_spots.size(); i++) {
		if (tihon->_spots[i]._staticsId == staticsId) {
			result.x = tihon->_spots[i]._x;
			result.y = tihon->_spots[i]._y;
			return result;
		}
	}

	return result;
}

// tihon_isScrollObject (406030): the dialog of the scene runs and Tihon is the one who talks
bool tihon_isScrollObject() {
	if (!g_ngi->_currentScene)
		return false;

	DialogController *dialog = g_ngi->_currentScene->_dialogs;

	if (dialog && dialog->isTalking(0))
		return dialog->isObjectTalking(ANI_TIHON);

	return false;
}

// ---- The hint button (406450 to 406630) ----

// hintButton_ctor (406450): the pictures of SC_COMMON, normal and hover
void hintButton_ctor(HintButton *button) {
	Scene *common = g_ngi->findSceneEnsureLoaded(SC_COMMON);

	button->_pictures.clear();
	button->_marker = nullptr;
	button->_current = nullptr;
	button->_pictures.push_back(common->findPictureObjectById(PIC_HINT_BUTTON, 0));
	button->_pictures.push_back(common->findPictureObjectById(PIC_HINT_BUTTONS, 0));
	button->_x = 700;
	button->_y = 530;
}

// hintButton_dtor (406520)
void hintButton_dtor(HintButton *button) {
	button->_marker = nullptr;
	button->_current = nullptr;
	button->_pictures.clear();
}

// hintButton_setState (406580): 0 none, 1 normal, 2 hover
void hintButton_setState(HintButton *button, int state) {
	if (state == 0)
		button->_current = nullptr;
	else if (state == 1)
		button->_current = button->_pictures[0];
	else if (state == 2)
		button->_current = button->_pictures[1];
}

// hintButton_render (4065C0)
void hintButton_render(HintButton *button) {
	const Common::Rect &rc = g_ngi->_sceneRect;

	if (button->_current)
		button->_current->renderAtPos(rc.left + button->_x, rc.top + button->_y);

	if (button->_marker)
		button->_marker->renderAtPos(rc.left + 570, rc.top + 570);
}

// hintButton_setPos (406610)
void hintButton_setPos(HintButton *button, int x, int y) {
	button->_x = x;
	button->_y = y;
}

// hintButton_resetPos (406630)
void hintButton_resetPos(HintButton *button) {
	button->_x = 700;
	button->_marker = nullptr;
	button->_y = 530;
}

// ---- Alesha (40FD60, 40FE00) ----

// alesha_alignToMovementEnd (40FD60): Alesha at the end of his movement, then the statics
void alesha_alignToMovementEnd(int staticsId) {
	Movement *movement = g_alesha->currMovement();

	if (movement) {
		const int endStatics = movement->_nextStatic->_id & 0xFFFF;
		const Common::Point size = movement->getMovementSize(1, endStatics);

		g_alesha->setStatic(endStatics);

		const int y = g_alesha->pivotY() - size.y;

		g_alesha->setPos(g_alesha->pivotX() - size.x, y);
	}

	if (static_cast<int16>(staticsId))
		g_alesha->setStatic(staticsId);
}

// alesha_makeWalkQueue (40FE00): the walk of Alesha to (x, y), ending in the statics ST_AL_E
MessageQueue *alesha_makeWalkQueue(int x, int y, int align, Command *extra) {
	if (align)
		alesha_alignToMovementEnd(0);

	if (!extra) {
		MessageQueue *queue = g_sceneMctl->startMove(g_alesha, x, y, 1, ST_AL_E);

		if (queue)
			queue->setFlags(queue->getFlags() | 1);

		return queue;
	}

	MessageQueue *queue = g_sceneMctl->makeQueue(g_alesha, x, y, 1, ST_AL_E);

	if (!queue)
		return queue;

	queue->addCommandToFront(extra);
	queue->setFlags(queue->getFlags() | 1);

	if (queue->run(g_alesha))
		return queue;

	delete queue;
	return nullptr;
}

// ---- The horse (404E40 to 405710) ----

// horse_ctor (404E40): ANI_HORSE of SC_COMMON, or the global one
Horse::Horse() {
	_picture = nullptr;
	_queue = nullptr;
	_ani = g_ngi->findScene(SC_COMMON)->findAniObjectByCopy(ANI_HORSE, -1);

	if (!_ani)
		_ani = GameLoader_findGlobalAniById(g_ngi->_gameLoader.get(), _aniId);

	static const int kMovements[4][5] = {
		{ 1677, 1713, 1742, 1743, 1682 },
		{ 1744, 1748, 1749, 1750, 1747 },
		{ 1751, 1755, 1756, 1757, 1754 },
		{ 1758, 1762, 1763, 1764, 1761 }
	};

	memcpy(_movements, kMovements, sizeof(_movements));
}

// horse_dtor (404FA0): the story goes on by the scene
Horse::~Horse() {
	g_horse = nullptr;
	g_ngi->_modalObject = nullptr;

	// guard: the original reads the scene without a test
	if (!g_ngi->_currentScene)
		return;

	switch (g_ngi->_currentScene->_sceneId) {
	case SC_15:
		g_ngi->_gameLoader->preloadScene(SC_14, QU_SC14_FROM_SC15);
		break;
	case SC_17:
		g_ngi->_gameLoader->preloadScene(SC_21, QU_SC21_ENTER);
		break;
	case SC_68:
		g_ngi->_gameLoader->preloadScene(SC_68, SC_CREDITS);
		break;
	case SC_23: {
		Command *cmd = new Command(0, kCmdMessage, MSG_SHOW_VIDEO, 0, 0, 0, 1, 0, 0, 0);

		cmd->_excFlags |= 3;
		cmd->postMessage();
		break;
	}
	case SC_61:
		runQueueCopy(QU_SC61_HORSE_END, 1);
		break;
	case SC_41:
		runQueueCopy(QU_SC41_HORSE_END, 1);
		break;
	default:
		break;
	}
}

// Scene_runQueueByIdWithAni (404000): a copy of the queue of the current scene runs, no animation
bool Horse::runQueueCopy(int queueId, int flags) {
	MessageQueue *queue = g_ngi->_currentScene->findMessageQueue(queueId);

	if (!queue)
		return false;

	MessageQueue *copy = new MessageQueue(queue, 0, 0);

	copy->setFlags(flags | copy->getFlags());

	if (!copy->run(nullptr)) {
		delete copy;
		return false;
	}

	return true;
}

// horse_handleMessage (405710): a click or a key stops the talk
bool Horse::handleMessage(Command *cmd) {
	if (cmd->_cmd == kCmdMessage && (cmd->_messageNum == kMsgLButtonDown || cmd->_messageNum == kMsgKeyDown)) {
		if (g_ngi->_currentScene) {
			DialogController *dialog = g_ngi->_currentScene->_dialogs;

			if (dialog)
				dialog->stopTalk(0);
		}
	}

	return false;
}

// horse_init (4056B0): runs while the queue of the horse has commands
bool Horse::init(int counterdiff) {
	if (g_ngi->_currentScene) {
		g_ngi->_currentScene->update(counterdiff);
		processMessages();
	}

	// guard: the original reads a queue that compact deleted; look for it in the list
	bool gone = _queue != nullptr;

	for (uint i = 0; gone && i < g_ngi->_globalMessageQueueList->size(); i++)
		gone = (*g_ngi->_globalMessageQueueList)[i] != _queue;

	if (!_queue || (!gone && _queue->getCount()))
		return true;

	_queue = nullptr;

	if (_picture) {
		_picture->_flags &= ~4;
		_picture = nullptr;
	}

	return false;
}

// horse_update (4055B0)
void Horse::update() {
	if (!_picture) {
		g_ngi->_currentScene->render();
		return;
	}

	_picture->render();
	_ani->render();
	g_ngi->_currentScene->_dialogs->render();
}

// horse_getAppearFadeIds (4050F0): appear and fade movement of the row of a talk movement
bool Horse::getAppearFadeIds(int16 talkId, int16 &appear, int16 &fade) const {
	for (int row = 0; row < 4; row++) {
		for (int talk = 1; talk < 4; talk++) {
			if (static_cast<int16>(_movements[row][talk]) == talkId) {
				appear = static_cast<int16>(_movements[row][0]);
				fade = static_cast<int16>(_movements[row][4]);
				return true;
			}
		}
	}

	return false;
}

// horse_getAnchorPos (4055F0): the direction 0 up, 1 down, 2 left, 3 right
Common::Point Horse::getAnchorPos(int direction) const {
	const Common::Rect &rc = g_ngi->_sceneRect;

	switch (direction) {
	case 0:
		return Common::Point(rc.left + 400, rc.top + _anchorOfsY);
	case 1:
		return Common::Point(rc.left + 400, rc.bottom - _anchorOfsY);
	case 2:
		return Common::Point(rc.left + _anchorOfsY, rc.top + 300);
	case 3:
		return Common::Point(rc.right - _anchorOfsY, rc.top + 300);
	default:
		return Common::Point(0, 0);
	}
}

// horse_startTalk (405150): direction -1 is taken from the movement of the part
bool Horse::startTalk(int direction, uint talkId, int16 pictureId) {
	DialogPart *part = nullptr;

	if (g_ngi->_currentScene) {
		DialogController *dialog = g_ngi->_currentScene->_dialogs;

		for (uint i = 0; dialog && i < dialog->getPartList().size() && !part; i++) {
			DialogPart *item = dialog->getPartList()[i];

			if (talkId == static_cast<uint>(item->_id))
				part = item;
		}
	}

	int dir = direction;

	if (part) {
		if (direction == -1 && talkId > 3) {
			switch (static_cast<int16>(part->_movementId)) {
			case 0x6D4:
			case 0x6D5:
			case 0x6D6:
				dir = 1;
				break;
			case 0x6B1:
			case 0x6CE:
			case 0x6CF:
				dir = 0;
				break;
			case 0x6E2:
			case 0x6E3:
			case 0x6E4:
				dir = 3;
				break;
			default:
				dir = 2;
				break;
			}
		}

		for (int talk = 1; talk < 4; talk++)
			part->_movements.push_back(_ani->getMovement(static_cast<int16>(_movements[dir][talk])));
	}

	_queue = new MessageQueue(g_ngi->_globalMessageQueueList->compact());

	Command *cmd = new Command();

	cmd->_cmd = kCmdShow;
	cmd->_parentId = static_cast<int16>(_aniId);
	cmd->_param = -1;
	cmd->_messageNum = _movements[dir][0];

	const Common::Point anchor = getAnchorPos(dir);

	cmd->_x = anchor.x;
	cmd->_y = anchor.y;
	cmd->_z = -100;
	cmd->_excFlags = 3;
	_queue->addCommandToFront(cmd);

	cmd = new Command();
	cmd->_cmd = kCmdStartMovement;
	cmd->_parentId = static_cast<int16>(_aniId);
	cmd->_param = -1;
	cmd->_wait = 1;
	cmd->_messageNum = _movements[dir][0];
	_queue->addCommandToEnd(cmd);

	if (talkId < 4) {
		cmd = new Command();
		cmd->_cmd = kCmdStartMovement;
		cmd->_parentId = static_cast<int16>(_aniId);
		cmd->_param = -1;
		cmd->_wait = 1;
		cmd->_messageNum = _movements[dir][talkId];
		cmd->_excFlags = 2;
		_queue->addCommandToEnd(cmd);
	} else {
		cmd = new Command();
		cmd->_cmd = 11;
		cmd->_parentId = static_cast<int16>(_aniId);
		cmd->_param = -1;
		cmd->_messageNum = talkId;
		cmd->_wait = 1;
		cmd->_excFlags = 2;
		_queue->addCommandToEnd(cmd);

		cmd = new Command();
		cmd->_cmd = kCmdSetStatic;
		cmd->_parentId = static_cast<int16>(_aniId);
		cmd->_param = -1;
		cmd->_messageNum = static_cast<uint16>(_ani->getMovement(static_cast<int16>(_movements[dir][4]))->_nextStatic->_id);
		cmd->_excFlags = 3;
		_queue->addCommandToEnd(cmd);
	}

	cmd = new Command();
	cmd->_cmd = kCmdStartMovement;
	cmd->_parentId = static_cast<int16>(_aniId);
	cmd->_param = -1;
	cmd->_messageNum = _movements[dir][4];
	cmd->_wait = 1;
	cmd->_excFlags = 2;
	_queue->addCommandToEnd(cmd);

	cmd = new Command();
	cmd->_cmd = kCmdHide;
	cmd->_parentId = static_cast<int16>(_aniId);
	cmd->_param = -1;
	cmd->_wait = 0;
	cmd->_excFlags = 3;
	_queue->addCommandToEnd(cmd);

	stopAllSoundStreams();
	soundLists_stopAll();
	_ani->stopMovement();
	_picture = g_ngi->_currentScene->findPictureObjectById(pictureId, 0);
	g_ngi->_modalObject = this;

	return _queue->run(nullptr);
}

} // End of namespace Popovich

} // End of namespace NGI

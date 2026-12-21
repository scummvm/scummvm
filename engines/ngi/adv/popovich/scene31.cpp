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

#include "common/system.h"

#include "ngi/ngi.h"
#include "ngi/gameloader.h"
#include "ngi/inventory.h"
#include "ngi/messages.h"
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
	// consts begin
	PIC_CSR_DEFAULT = 311,
	PIC_CSR_ITN = 312,
	ANI_ALESHA = 317,
	ST_AL_SE = 345,
	ANI_TIHON = 400,
	ANI_SC31_PODKOVA = 697,
	ANI_SC31_DOSKA02 = 701,
	ANI_SC31_DOSKA04 = 710,
	ANI_SC31_DOSKA05 = 713,
	ANI_SC31_DOSKA06 = 714,
	ANI_SC31_DOSKA07 = 715,
	ANI_SC31_DOSKA08 = 716,
	ANI_SC31_DOSKA09 = 717,
	ANI_SC31_DOSKA10 = 718,
	ANI_SC31_DOSKA11 = 719,
	ANI_SC31_DOSKA12 = 720,
	ANI_SC31_DOSKA13 = 721,
	ANI_SC31_DOSKA15 = 722,
	PIC_SC31_TO_SC32 = 877,
	MV_AL_NEP_1 = 1093,
	MV_AL_NEP_2 = 1094,
	MV_AL_NEP_3 = 1095,
	MV_AL_NEP_4 = 1096,
	MV_AL_NEP_6 = 1097,
	MV_AL_NEP_7 = 1098,
	MV_AL_NEP_8 = 1099,
	MV_AL_NEP_9 = 1100,
	MSG_TIHON_OUT = 1264,
	QU_SC31_TIHON_GOUT = 1270,
	ANI_HORSE = 1676,
	TK_SC31_AL_002 = 2199,
	MV_TIH_NEP_8 = 2472,
	QU_SC31_BRIDGE_INCORRECT = 2528,
	MSG_RESET_BRIDGE = 2529,
	SND_31_008 = 6320,
	SND_31_009 = 6321,
	SND_31_010 = 6620,
	SND_13_018 = 7342,
	MSG_TAKE_PODKOVA = 7564,
	SND_31_016 = 7565
	// consts end
};

const int kBoards = 15;

// the slots of the bridge (47F1D8): the position and whether a board lies there
struct Slot {
	int _x;
	int _y;
	int _occupied;
};

// 47F160: the places of the 15 slots
const int kSlotPlaces[kBoards][2] = {
	{ 382, 475 }, { 410, 489 }, { 442, 475 }, { 473, 472 }, { 501, 484 },
	{ 487, 423 }, { 465, 406 }, { 443, 414 }, { 424, 418 }, { 403, 413 },
	{ 421, 365 }, { 439, 362 }, { 454, 364 }, { 470, 361 }, { 487, 365 }
};

// 47F100: where the 12 boards that lie in the scene list after DOSKA02 go back to
const int kBoardHomes[12][2] = {
	{ 95, 443 }, { 244, 442 }, { 130, 436 }, { 750, 446 }, { 782, 446 }, { 203, 442 },
	{ 59, 439 }, { 21, 448 }, { 675, 438 }, { 626, 441 }, { 162, 441 }, { 708, 455 }
};

// kBoardIds (470760): the board that belongs on every slot, 0 for a slot that is never moved
const uint16 kBoardIds[kBoards] = {
	0, ANI_SC31_DOSKA02, 0, ANI_SC31_DOSKA04, ANI_SC31_DOSKA05, ANI_SC31_DOSKA06, ANI_SC31_DOSKA07,
	ANI_SC31_DOSKA08, ANI_SC31_DOSKA09, ANI_SC31_DOSKA10, ANI_SC31_DOSKA11, ANI_SC31_DOSKA12,
	ANI_SC31_DOSKA13, 0, ANI_SC31_DOSKA15
};

// scene31_initScaleDelta (4128C0): g_scaleDelta (47F298)
const double g_scaleDelta = 1.0 - 0.45;

Slot g_slots[kBoards]; // 47F1D8
AniObject *g_podkova; // 47F2A0
AniObject *g_dragged; // 47F2A4
uint16 g_clickedId; // 47F2A8
MctlGrid *g_grid; // 47F2AC
PSound *g_soundPlace; // 47F2B0
PSound *g_soundRefuse; // 47F2B4
PSound *g_soundSolved; // 47F2B8
int g_resetBoard; // 47F2BC
int g_resetTick; // 47F2C0
int g_resetting; // 47F2C4
int g_solved; // 47F2C8
int g_hoverItem; // 47F2CC

// scene31_calcScale (412B90)
double scene31_calcScale(int y) {
	double result = 1.0;

	if (y) {
		if (y >= 430)
			return result;

		if (y > 230)
			return 1.0 - (double)(430 - y) * g_scaleDelta * 0.005;

		return 0.45;
	}

	if (g_solved)
		return 0.45;

	return result;
}

// scene31_updateHeroScale (412BF0)
void scene31_updateHeroScale() {
	double scale = scene31_calcScale(g_alesha->getPosY());

	g_alesha->_scale = scale;
	g_ngi->_behaviorManager->enableAllQueuesForAni(g_alesha, scale >= 1.0);

	scale = scene31_calcScale(g_tihonAni->getPosY());
	g_tihonAni->_scale = scale;
	g_ngi->_behaviorManager->enableAllQueuesForAni(g_tihonAni, scale >= 1.0);
}

// scene31_setPassage (412C90)
void scene31_setPassage(Scene *scene, int open) {
	if (open) {
		g_grid->fillCells(12, 30, 14, 50, 0);
		return;
	}

	g_grid->fillCells(12, 30, 12, 50, 0);
	g_grid->fillCells(13, 30, 13, 33, 0);
}

// scene31_isObjectAt (412CE0)
bool scene31_isObjectAt(Scene *scene, int x, int y) {
	return scene->findAniObjectAtPos(x, y) != nullptr;
}

// the first statics of the animation is its idle one
bool isFirstStatics(AniObject *ani) {
	// guard: the original reads the list head without a test
	if (ani->_staticsList.empty())
		return false;

	return ani->getStaticsId() == ani->_staticsList[0]->_id;
}

// scene31_canPickAtCursor (412D10)
bool scene31_canPickAtCursor() {
	if (g_dragged)
		return true;

	AniObject *ani = g_ngi->_currentScene->findAniObjectAtPos(g_ngi->_mouseVirtX, g_ngi->_mouseVirtY);

	if (!ani)
		return false;

	if (ani->_id == ANI_ALESHA || ani->_id == ANI_TIHON || ani->_id == ANI_SC31_PODKOVA)
		return false;

	return !isFirstStatics(ani);
}

// scene31_nearestSlot (412DD0)
int scene31_nearestSlot() {
	int nearest = 0;
	float best = 1000.0f;

	for (int i = 0; i < kBoards; i++) {
		const Common::Point pos = g_dragged->getPos();
		const int dy = pos.y - g_slots[i]._y;
		const double distance = sqrt((double)((pos.x - g_slots[i]._x) * (pos.x - g_slots[i]._x) + dy * dy));

		if (distance < best) {
			best = (float)distance;
			nearest = i;
		}
	}

	return nearest;
}

// scene31_getDragMovement (412D90)
Movement *scene31_getDragMovement() {
	const int slot = scene31_nearestSlot();
	int index = 2;

	if (slot > 4 && slot < 10)
		return g_dragged->getMovementByIndex(3);

	if (slot > 9)
		index = 4;

	return g_dragged->getMovementByIndex(index);
}

// scene31_showDraggedItem (412E40)
void scene31_showDraggedItem() {
	if (!g_dragged)
		return;

	for (int i = 2; i != 0; --i) {
		Movement *movement = scene31_getDragMovement();

		if (!movement)
			continue;

		// guard: the original reads the first statics of the movement without a test
		Statics *statics = movement->_prevStatic;

		if (!statics)
			continue;

		const Dims size = statics->getDimensions();
		const Bitmap *bitmap = statics->getPixelData();

		if (!bitmap || !bitmap->_surface)
			continue;

		// the first opaque pixel of the raw picture, which holds its rows from the bottom
		const int width = bitmap->_width;
		int found = 0;

		for (; found < width * bitmap->_height; found++) {
			const uint32 *row = reinterpret_cast<const uint32 *>(bitmap->_surface->getBasePtr(0, bitmap->_height - 1 - found / width));

			if ((row[found % width] & 0xFF000000) == 0xFF000000)
				break;
		}

		g_dragged->show1(g_ngi->_mouseVirtX + size.x / 2 - found % width, g_ngi->_mouseVirtY + found / width - size.y / 2,
				movement->_id, 0);
	}
}

// scene31_grabClickedItem (412F20)
AniObject *scene31_grabClickedItem() {
	AniObject *ani = g_ngi->_currentScene->findAniObjectById(g_clickedId, -1);

	g_clickedId = 0;
	return ani;
}

// scene31_findItemAtCursor (412F50)
AniObject *scene31_findItemAtCursor() {
	AniObject *ani = g_ngi->_currentScene->findAniObjectAtPos(g_ngi->_mouseVirtX, g_ngi->_mouseVirtY);

	if (!ani)
		return nullptr;

	if (ani->_id == ANI_ALESHA || ani->_id == ANI_TIHON || ani->_id == ANI_SC31_PODKOVA || ani->_id == ANI_HORSE
			|| isFirstStatics(ani))
		return nullptr;

	return ani;
}

// scene31_freeSlotOfDragged (412FC0)
void scene31_freeSlotOfDragged() {
	if (!g_dragged || g_dragged->getPos().y >= 550)
		return;

	for (int i = 0; i < kBoards; i++) {
		const Common::Point pos = g_dragged->getPos();

		if (g_slots[i]._x == pos.x && g_slots[i]._y == pos.y) {
			g_slots[i]._occupied = 0;
			return;
		}
	}
}

// scene31_returnItem (413020)
void scene31_returnItem() {
	if (!g_dragged) {
		g_dragged = scene31_findItemAtCursor();
		scene31_freeSlotOfDragged();

		if (!g_dragged)
			return;
	}

	Scene *scene = g_ngi->_currentScene;
	int x = 0;
	int y = 0;
	uint first = 0;

	while (first < scene->_aniObjects.size() && scene->_aniObjects[first]->_id != ANI_SC31_DOSKA02)
		first++;

	if (first < scene->_aniObjects.size()) {
		// guard: the original follows the list past its end
		for (uint i = 0; i < 12 && first + i < scene->_aniObjects.size(); i++) {
			if (scene->_aniObjects[first + i]->_id == g_dragged->_id) {
				x = kBoardHomes[i][0];
				y = kBoardHomes[i][1];
				break;
			}
		}
	}

	// guard: the original reads the first statics without a test
	if (!g_dragged->_staticsList.empty())
		g_dragged->setCurStatics(g_dragged->_staticsList[0]);

	g_dragged->setPos(x, y);
	g_dragged->_objectFlags |= 0x80;
	g_dragged = nullptr;
	hintButton_setState(g_hintButton, 0);
	sound_playById(SND_13_018, 0, 0, -1);
}

// scene31_clickPickOrPlace (413100)
void scene31_clickPickOrPlace() {
	if (g_dragged) {
		const int slot = scene31_nearestSlot();

		if (g_slots[slot]._occupied) {
			g_soundRefuse->play(0, 0, -1);
			return;
		}

		g_dragged->setPos(g_slots[slot]._x, g_slots[slot]._y);
		g_slots[slot]._occupied = 1;

		Movement *movement = scene31_getDragMovement();
		const Common::Point pos = g_dragged->getPos();

		g_dragged->show1(pos.x, pos.y, movement->_id, 0);
		g_dragged->_objectFlags |= 0x80;
		g_dragged = nullptr;
		g_soundPlace->play(0, 0, -1);
		return;
	}

	g_dragged = scene31_findItemAtCursor();

	if (g_dragged) {
		hintButton_setState(g_hintButton, 2);
		g_dragged->_objectFlags &= ~0x80;
	}

	scene31_freeSlotOfDragged();
}

// scene31_isItemAtSlot (4131F0)
bool scene31_isItemAtSlot(Scene *scene, uint16 id, int x, int y) {
	if (id == 0)
		return true;

	AniObject *ani = scene->findAniObjectById(id, -1);

	if (!ani)
		return false;

	const Common::Point pos = ani->getPos();

	return x == pos.x && y == pos.y;
}

// scene31_refuseToLeave (4132C0)
void scene31_refuseToLeave() {
	MessageQueue *queue = g_alesha->getMessageQueue();

	if (queue && (queue->getFlags() & 1))
		return;

	g_tihonAni->getMessageQueue();

	int movementId;

	switch (g_alesha->getStaticsId()) {
	case 335:
		movementId = MV_AL_NEP_8;
		break;
	case 337:
		movementId = MV_AL_NEP_7;
		break;
	case 339:
		movementId = MV_AL_NEP_4;
		break;
	case 341:
		movementId = MV_AL_NEP_1;
		break;
	case 345:
		movementId = MV_AL_NEP_3;
		break;
	case 347:
		movementId = MV_AL_NEP_6;
		break;
	case 349:
		movementId = MV_AL_NEP_9;
		break;
	default:
		movementId = MV_AL_NEP_2;
		break;
	}

	if (queue) {
		Command *cmd = new Command();

		cmd->_cmd = kCmdStartMovement;
		cmd->_wait = 1;
		cmd->_parentId = ANI_ALESHA;
		cmd->_messageNum = movementId;
		cmd->_param = -1;
		cmd->_excFlags = 2;
		queue->addCommandToFront(cmd);
	} else {
		g_alesha->startMovement(movementId, 0, -1);
	}

	if (!g_tihonAni->currMovement())
		g_tihonAni->startMovement(MV_TIH_NEP_8, 0, -1);
}

// scene31_onExitClick (413450)
bool scene31_onExitClick() {
	if (g_dragged || g_ngi->_currentScene->getPictureObjectIdAtPos(g_ngi->_mouseVirtX, g_ngi->_mouseVirtY) != PIC_SC31_TO_SC32)
		return false;

	scene31_refuseToLeave();
	return true;
}

// scene31_checkBridgeCorrect (413720)
bool scene31_checkBridgeCorrect(Scene *scene) {
	for (int i = 0; i < kBoards; i++) {
		if (!scene31_isItemAtSlot(scene, kBoardIds[i], g_slots[i]._x, g_slots[i]._y))
			return false;
	}

	return true;
}

// scene31_allSlotsFilled (413770)
bool scene31_allSlotsFilled() {
	for (int i = 0; i < kBoards; i++) {
		if (!g_slots[i]._occupied)
			return false;
	}

	return true;
}

// the two bridge sequences: Alesha walks to Tihon, talks, then the queue of the end runs
void runBridgeQueue(int queueId) {
	g_alesha->setFlags(g_alesha->_flags & 0xFEFF);
	g_alesha->stopMovement();

	MessageQueue *queue = g_grid->makeQueue(g_alesha, ANI_TIHON, 550, 1, ST_AL_SE);

	g_alesha->setFlags(g_alesha->_flags | 0x100);

	if (!queue)
		return;

	Command *cmd = new Command();

	cmd->_cmd = 11;
	cmd->_parentId = ANI_ALESHA;
	cmd->_param = -1;
	cmd->_messageNum = TK_SC31_AL_002;
	cmd->_wait = 1;
	cmd->_excFlags = 2;
	queue->addCommandToEnd(cmd);

	cmd = new Command();
	cmd->_cmd = kCmdQueue;
	cmd->_messageNum = queueId;
	cmd->_wait = 1;
	cmd->_excFlags |= 2;
	queue->addCommandToEnd(cmd);

	cmd = new Command(g_alesha->_id, kCmdSetFlags, 256, 0, 0, 0, 1, 0, 0, 0);
	cmd->_excFlags |= 3;
	cmd->_z = 256;
	cmd->_messageNum = 0;
	queue->addCommandToEnd(cmd);

	queue->setFlags(queue->getFlags() | 1);

	if (!queue->run(g_alesha))
		delete queue;
}

// scene31_bridgeCorrectSequence (413790)
int scene31_bridgeCorrectSequence(Scene *scene, int run) {
	scene31_setPassage(scene, 0);

	for (uint i = 0; i < scene->_aniObjects.size(); i++) {
		AniObject *ani = scene->_aniObjects[i];

		if (ani->_id == ANI_ALESHA || ani->_id == ANI_TIHON || ani->_id == ANI_SC31_PODKOVA)
			ani->_objectFlags |= 0x100;
		else
			ani->_objectFlags &= ~0x100;
	}

	if (run)
		runBridgeQueue(QU_SC31_TIHON_GOUT);

	return 1;
}

// scene31_bridgeIncorrectSequence (4139C0)
void scene31_bridgeIncorrectSequence() {
	g_solved = 1;
	runBridgeQueue(QU_SC31_BRIDGE_INCORRECT);
}

// scene31_resetBridgeStep (413BA0)
void scene31_resetBridgeStep() {
	if (g_resetBoard == 15) {
		g_resetting = 0;
		g_solved = 0;
	} else if (g_resetTick == 4) {
		// guard: the original reads the board ids past the table
		for (; !g_dragged && g_resetBoard < kBoards; ++g_resetBoard)
			g_dragged = g_ngi->_currentScene->findAniObjectById(kBoardIds[g_resetBoard], -1);

		scene31_freeSlotOfDragged();
		scene31_returnItem();
		g_resetTick = 0;
	} else {
		++g_resetTick;
	}
}

// scene31_updateHandCursor (413C30)
void scene31_updateHandCursor() {
	if (g_solved)
		hintButton_setState(g_hintButton, 0);
	else
		hintButton_setState(g_hintButton, 2);
}

// scene31_setObjectsHoverable (413C60)
void scene31_setObjectsHoverable(Scene *scene) {
	// guard: the original reads the list head without a test
	if (scene->_aniObjects.empty())
		return;

	const int first = scene->_aniObjects[0]->_objectFlags;

	if (g_dragged) {
		if (!(first & 0x100))
			return;

		for (uint i = 0; i < scene->_aniObjects.size(); i++)
			scene->_aniObjects[i]->_objectFlags &= ~0x100;
	} else if (!(first & 0x100)) {
		for (uint i = 0; i < scene->_aniObjects.size(); i++)
			scene->_aniObjects[i]->_objectFlags |= 0x100;
	}
}

// scene31_initSlots (413E10): the slots from the places and what stands on them
void scene31_initSlots(Scene *scene) {
	for (int i = 0; i < kBoards; i++) {
		g_slots[i]._x = kSlotPlaces[i][0];
		g_slots[i]._y = kSlotPlaces[i][1];
		g_slots[i]._occupied = scene31_isObjectAt(scene, g_slots[i]._x, g_slots[i]._y);
	}

	g_slots[13]._occupied = 1;
	g_slots[2]._occupied = 1;
	g_slots[0]._occupied = 1;
}

// SetCursorPos of the original: the screen position of the pointer
void setCursorPos(int x, int y) {
	g_ngi->_system->warpMouse(x, y);
	g_ngi->_mouseScreenPos = Common::Point(x, y);
}

}

// scene31_updateCursor (413240)
int scene31_updateCursor(int *cursor, int objectId, CObject *arg3) {
	if (g_dragged) {
		if (g_ngi->_mouseVirtX > 550)
			setCursorPos(550, g_ngi->_mouseVirtY);

		if (g_ngi->_mouseVirtX < 300)
			setCursorPos(300, g_ngi->_mouseVirtY);

		if (g_ngi->_mouseVirtY < 300)
			setCursorPos(g_ngi->_mouseVirtX, 300);

		*cursor = PIC_CSR_DEFAULT;
	}

	if (g_hoverItem)
		*cursor = PIC_CSR_ITN;

	return g_hoverItem;
}

// scene31_updateScreen (4134A0)
void scene31_updateScreen() {
	scene31_showDraggedItem();
	hintButton_render(g_hintButton);
}

// scene31_handler (4134B0)
int scene31_handler(Command *cmd) {
	if (cmd->_cmd != kCmdMessage) {
		if (cmd->_cmd == kCmdPostQueueHead) {
			if (!g_solved && g_clickedId)
				g_dragged = scene31_grabClickedItem();

			if (g_dragged) {
				hintButton_setState(g_hintButton, 2);
				g_dragged->_objectFlags &= ~0x80;
				return 0;
			}
		} else if (cmd->_cmd == kCmdObjectInteraction && !g_solved) {
			if (cmd->_x != ANI_SC31_PODKOVA && cmd->_x != ANI_TIHON)
				g_clickedId = cmd->_x;
		}

		return 0;
	}

	Scene *scene = g_ngi->_currentScene;

	switch (cmd->_messageNum) {
	case 109:
		scene31_bridgeCorrectSequence(scene, 1);
		g_solved = 1;
		break;
	case MSG_TIHON_OUT:
		scene31_setPassage(scene, 1);
		break;
	case MSG_RESET_BRIDGE:
		g_resetBoard = 0;
		g_resetTick = 4;
		g_resetting = 1;
		break;
	case MSG_TAKE_PODKOVA:
		sound_playById(SND_31_016, 0, 0, -1);
		break;
	case kMsgRButtonDown2004:
		if (!g_solved)
			scene31_returnItem();
		break;
	case kMsgLButtonDown:
		if (g_solved || scene31_onExitClick())
			return 0;

		scene31_clickPickOrPlace();

		if (scene31_checkBridgeCorrect(scene)) {
			g_solved = scene31_bridgeCorrectSequence(scene, 1);
			g_soundSolved->play(0, 0, -1);
			return 0;
		}

		if (scene31_allSlotsFilled())
			scene31_bridgeIncorrectSequence();

		break;
	case kMsgLButtonUp:
		scene31_updateHandCursor();
		break;
	case kMsgMouseMove:
		if (g_solved) {
			g_hoverItem = 0;
		} else {
			g_hoverItem = scene31_canPickAtCursor();
			scene31_updateHandCursor();
		}
		break;
	case kMsgUpdate: {
		MctlCompound *compound = getSc2MctlCompoundBySceneId(scene->_sceneId);

		if (g_hoverItem)
			compound->deactivate();
		else
			compound->activate();

		tihon_update(g_tihon);
		scene31_updateHeroScale();

		if (!g_solved)
			scene31_setObjectsHoverable(scene);

		if (g_resetting)
			scene31_resetBridgeStep();
		break;
	}
	default:
		break;
	}

	return 0;
}

// scene31_initScene (413CD0)
void scene31_initScene(Scene *sc) {
	g_hoverItem = 0;
	g_solved = 0;
	g_dragged = nullptr;
	g_clickedId = 0;
	g_podkova = sc->findAniObjectById(ANI_SC31_PODKOVA, -1);

	// unusedSceneDy (4809AC) is only written (resetGlobals_4809A8)
	MctlCompound *compound = getSc2MctlCompoundBySceneId(sc->_sceneId);
	Scene *current = g_ngi->_currentScene;

	g_ngi->_currentScene = sc;
	MotionController *tihonMotion = MctlCompound_getMotionController(compound, 1);

	tihonMotion->attachObject(g_tihonAni);
	g_ngi->_currentScene = current;

	g_grid = static_cast<MctlGrid *>(MctlCompound_getMotionController(compound, 0));
	tihon_setMotion(g_tihon, MctlCompound_getMotionController(compound, 1));
	tihon_setCellGrid(g_tihon, g_grid);
	tihon_clearPositions(g_tihon);
	scene31_setObjectsHoverable(sc);
	scene31_initSlots(sc);

	if (scene31_checkBridgeCorrect(sc)) {
		g_solved = 1;
		scene31_bridgeCorrectSequence(sc, 0);
	} else {
		g_resetBoard = 0;
		g_resetTick = 0;
	}

	g_resetting = 0;
	g_soundPlace = sound_findById(SND_31_008);
	g_soundRefuse = sound_findById(SND_31_010);
	g_soundSolved = sound_findById(SND_31_009);
	hintButton_resetPos(g_hintButton);
}

} // End of namespace Popovich

} // End of namespace NGI

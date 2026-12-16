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
#include "ngi/adv/popovich/logicvars.h"
#include "ngi/adv/popovich/sound.h"
#include "ngi/adv/popovich/ui.h"

namespace NGI {

namespace Popovich {

namespace {

enum {
	// consts begin
	ST_TIH_SE = 403,
	MSG_SHOW_MINISCREEN = 608,
	ANI_INV_NOTES = 845,
	SC_33 = 915,
	ANI_SC33_BEETLE = 923,
	ANI_SC33_DOOR = 926,
	MV_SC33_DR_OP = 927,
	ST_SC33_DR_OP = 928,
	ST_SC33_DR_CL = 930,
	MV_AL_TRY_TAKE_AXE = 938,
	SC_33_MINI = 953,
	ANI_SC33_MINI_STR1 = 954,
	ANI_SC33_MINI_STR2 = 955,
	ANI_SC33_MINI_STR3 = 972,
	ANI_SC33_MINI_STR4 = 973,
	ANI_SC33_MINI_STR5 = 974,
	ANI_SC33_MINI_STR6 = 975,
	ANI_SC33_MINI_STR7 = 976,
	MV_TIH_TRY_TAKE_AXE = 2290,
	PIC_SC33_MINI_CLOSE_ACT = 2446,
	SND_33_009 = 6550,
	PIC_CSR_BIG_9 = 7499,
	ANI_SC33_MINI_BAR = 7702,
	MV_SC33_MINI_BAR = 7703,
	ST_SC33_MINI_BAR_0 = 7704,
	SND_33_035 = 10077
	// consts end
};

const int kZones = 7;
const int kSequence = 6;

// kLockSequence (470788): the strings that open the lock
// kZoneStrings (470794): the string of every zone
const uint16 kLockSequence[kSequence] = {
	ANI_SC33_MINI_STR5, ANI_SC33_MINI_STR1, ANI_SC33_MINI_STR6, ANI_SC33_MINI_STR7, ANI_SC33_MINI_STR6, ANI_SC33_MINI_STR5
};
const uint16 kZoneStrings[kZones] = {
	ANI_SC33_MINI_STR1, ANI_SC33_MINI_STR2, ANI_SC33_MINI_STR3, ANI_SC33_MINI_STR4, ANI_SC33_MINI_STR5,
	ANI_SC33_MINI_STR6, ANI_SC33_MINI_STR7
};

// scene33Mini_createZones (414DA0): the four corners of every zone
const int kZoneCorners[kZones][8] = {
	{ 635, 61, 651, 72, 322, 507, 300, 491 },
	{ 560, 59, 583, 73, 287, 451, 265, 432 },
	{ 488, 65, 509, 77, 257, 400, 238, 383 },
	{ 415, 60, 438, 75, 225, 347, 205, 331 },
	{ 354, 62, 375, 74, 193, 305, 179, 289 },
	{ 293, 64, 312, 79, 165, 271, 147, 256 },
	{ 239, 66, 257, 77, 129, 242, 114, 227 }
};

AniObject *g_beetle; // 47F2F0
AniObject *g_door; // 47F2F4
PSound *g_soundDoor; // 47F2F8
int g_doorOpened; // 47F2FC
int g_axeStarted; // 47F300
int g_axeX; // 47F304
int g_axeY; // 47F308

// scene33_updateAleshaPriority (414400)
void scene33_updateAleshaPriority() {
	Movement *movement = g_alesha->currMovement();
	const int movementId = movement ? movement->_id : 0;

	g_alesha->_z = 5;

	if (g_doorOpened)
		g_alesha->_z = 160;
	else if (movementId == MV_AL_TRY_TAKE_AXE)
		g_alesha->_z = 1;
}

// scene33_openPassage (414450)
void scene33_openPassage(Scene *scene) {
	MctlCompound *compound = getSc2MctlCompoundBySceneId(scene->_sceneId);
	MctlGrid *grid = static_cast<MctlGrid *>(MctlCompound_getMotionController(compound, 0));

	grid->fillCells(6, 54, 8, 57, 0);
}

// scene33_updateQuestVar (414480)
void scene33_updateQuestVar() {
	if (getGameLoaderInventory()->getCountItemsWithId(ANI_INV_NOTES) != 0)
		logicVar_set(kVar_Tihon, 6);
	else if (logicVar_get(kVar_Svyatogor) != 0)
		logicVar_set(kVar_Tihon, 0);
	else
		logicVar_set(kVar_Tihon, 5);
}

// scene33_updateTihon (4144E0)
void scene33_updateTihon() {
	if (g_tihon->_walking) {
		g_tihonAni->_objectFlags &= ~0x100;

		if (!g_axeStarted)
			return;

		g_axeStarted = 0;
		scene33_updateQuestVar();
		return;
	}

	g_tihonAni->_objectFlags |= 0x100;

	if (g_axeX == g_tihon->_targetX && g_axeY == g_tihon->_targetY && !g_axeStarted) {
		g_axeStarted = 1;
		g_tihonAni->startMovement(MV_TIH_TRY_TAKE_AXE, 300, -1);
		logicVar_set(kVar_Tihon, 4);
	}

	if (!g_axeStarted)
		return;

	Movement *movement = g_tihonAni->currMovement();

	if (movement && movement->_id == MV_TIH_TRY_TAKE_AXE)
		g_tihonAni->_z = 1;
}

// the pixels of a picture as the image that menu_makeBackdrop lays over the screen
DibImage dibFromBitmap(const Bitmap *bitmap) {
	DibImage image;

	if (!bitmap || !bitmap->_surface)
		return image;

	image._width = bitmap->_width;
	image._height = bitmap->_height;
	image._pixels.resize(bitmap->_width * bitmap->_height);

	for (int y = 0; y < bitmap->_height; y++)
		memcpy(&image._pixels[y * bitmap->_width], bitmap->_surface->getBasePtr(0, y), 4 * bitmap->_width);

	return image;
}

// the modal of SC_33_MINI (vtable 4707A4): the lock of seven strings
class Scene33Mini : public BaseModalObject {
public:
	// scene33Mini_ctor (4148C0)
	Scene33Mini();
	// scene33Mini_dtor (414A10)
	~Scene33Mini() override;

	bool pollEvent() override { return false; }
	// scene33Mini_handleMessage (414B90)
	bool handleMessage(Command *cmd) override;
	// scene33Mini_init (414B10)
	bool init(int counterdiff) override;
	// scene33Mini_update (414AA0)
	void update() override;
	void saveload() override {}

	// the other members of the original
	void clearSequence();
	void createZones();
	void destroyZones();
	int hitTestZone();
	void onClick();
	bool checkSequence();
	bool isBusy();
	void openDoor();
	void close();

	Scene *_scene = nullptr; // +20
	UiButton *_closeButton = nullptr; // +24
	ReactPolygonal *_zones[kZones]; // +28
	uint16 _pressed[kSequence]; // +8
	int _timer = 0; // +56
	int _barShown = 0; // +60
	AniObject *_bar = nullptr; // +64
	int _matched = 0; // +68
};

// scene33Mini_ctor (4148C0)
Scene33Mini::Scene33Mini() {
	_scene = findScene(SC_33_MINI);

	// guard: the original reads the picture of the scene without a test
	BigPicture *picture = _scene->getBigPicture(0, 0);
	const DibImage image = dibFromBitmap(picture ? picture->getPixelData() : nullptr);

	menu_makeBackdrop(_scene, &image);
	_closeButton = new UiButton(_scene, PIC_SC33_MINI_CLOSE_ACT, PIC_SC33_MINI_CLOSE_ACT);
	_closeButton->setEnabled(1);
	clearSequence();
	createZones();
	_matched = 0;
	_timer = -1;
	_bar = _scene->findAniObjectById(ANI_SC33_MINI_BAR, -1);

	const int coin = logicVar_getState(kVar_Shlyapa, "\xD1\xEE\xE4\xE5\xF0\xE6\xE8\xF2 \xEC\xEE\xED\xE5\xF2\xF3"); // Содержит монету

	if (logicVar_get(kVar_Shlyapa) == coin) {
		_barShown = 1;
		_bar->show1(554, 529, MV_SC33_MINI_BAR, 0);
	} else {
		_barShown = 0;
		_bar->hide();
	}

	snd_toggleMute(true);
}

// scene33Mini_dtor (414A10)
Scene33Mini::~Scene33Mini() {
	delete _closeButton;
	GameLoader_unloadScene(g_ngi->_gameLoader.get(), _scene->_sceneId);
	_scene = nullptr;
	destroyZones();
	snd_toggleMute(false);
}

// scene33Mini_clearSequence (414D20)
void Scene33Mini::clearSequence() {
	for (int i = 0; i < kSequence; i++)
		_pressed[i] = 0;
}

// scene33Mini_createZones (414DA0)
void Scene33Mini::createZones() {
	for (int i = 0; i < kZones; i++)
		_zones[i] = new ReactPolygonal();

	for (int i = 0; i < kZones; i++) {
		_zones[i]->_points.resize(4);

		for (int j = 0; j < 4; j++) {
			_zones[i]->_points[j].x = kZoneCorners[i][2 * j];
			_zones[i]->_points[j].y = kZoneCorners[i][2 * j + 1];
		}
	}

	for (int i = 0; i < kZones; i++)
		_zones[i]->create();
}

// scene33Mini_destroyZones (415010)
void Scene33Mini::destroyZones() {
	for (int i = 0; i < kZones; i++) {
		delete _zones[i];
		_zones[i] = nullptr;
	}
}

// scene33Mini_hitTestZone (415030)
int Scene33Mini::hitTestZone() {
	for (int i = 0; i < kZones; i++) {
		if (_zones[i]->hitTest(g_ngi->_mouseScreenPos.x, g_ngi->_mouseScreenPos.y))
			return i;
	}

	return -1;
}

// scene33Mini_onClick (414BF0)
void Scene33Mini::onClick() {
	const int zone = hitTestZone();

	if (zone == -1 || kZoneStrings[zone] == 0)
		return;

	AniObject *ani = _scene->findAniObjectById(kZoneStrings[zone], -1);

	if (!ani)
		return;

	Movement *movement = ani->getMovementByIndex(1);

	if (!movement)
		return;

	ani->startMovement(movement->_id, 10, -1);

	for (int i = 0; i < kSequence; i++) {
		if (_pressed[i] == 0) {
			_pressed[i] = ani->_id;
			_timer = 24;
			return;
		}
	}
}

// scene33Mini_checkSequence (414C70)
bool Scene33Mini::checkSequence() {
	_matched = 0;

	for (int i = 0; i < kSequence; i++) {
		if (_pressed[i] != kLockSequence[i]) {
			if (_pressed[i] != 0)
				clearSequence();

			return false;
		}

		_matched++;
	}

	return true;
}

// scene33Mini_isBusy (414D60)
bool Scene33Mini::isBusy() {
	for (uint i = 0; i < _scene->_aniObjects.size(); i++) {
		AniObject *ani = _scene->_aniObjects[i];

		if (ani->currMovement() && _bar != ani)
			return true;
	}

	return _timer > 0;
}

// scene33Mini_openDoor (414CC0)
void Scene33Mini::openDoor() {
	Scene *scene = findScene(SC_33);
	AniObject *door = scene->findAniObjectById(ANI_SC33_DOOR, -1);

	door->show1(543, 431, MV_SC33_DR_OP, 0);
	g_soundDoor->play(0, 0, -1);
	close();
}

// scene33Mini_close (414D30)
void Scene33Mini::close() {
	clearSequence();

	BaseModalObject *modal = g_ngi->_modalObject;

	g_ngi->_modalObject = nullptr;
	delete modal;
}

// scene33Mini_handleMessage (414B90)
bool Scene33Mini::handleMessage(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return false;

	switch (cmd->_messageNum) {
	case kMsgLButtonDown:
		onClick();
		_closeButton->onLeftDown();
		return false;
	case kMsgKeyDown:
		if (cmd->_param != 27)
			return false;
		break;
	case kMsgRButtonDown2004:
	case PIC_SC33_MINI_CLOSE_ACT:
		break;
	default:
		return false;
	}

	close();
	return true;
}

// scene33Mini_init (414B10)
bool Scene33Mini::init(int counterdiff) {
	g_ngi->_cursorId = 311;

	Scene *current = g_ngi->_currentScene;

	g_ngi->_currentScene = _scene;
	_closeButton->updateHover();
	g_ngi->_currentScene = current;

	_scene->update(g_frameMs);

	if (hitTestZone() != -1)
		g_ngi->_cursorId = 312;

	g_ngi->setCursor(g_ngi->_cursorId);

	if (_timer > 0)
		_timer--;

	return true;
}

// scene33Mini_update (414AA0)
void Scene33Mini::update() {
	_scene->draw();
	_closeButton->draw();

	if (_barShown) {
		_bar->setStatic(ST_SC33_MINI_BAR_0);

		if (_matched) {
			_bar->startMovement(MV_SC33_MINI_BAR, 100, -1);

			// guard: the movement can fail to start
			if (_bar->currMovement())
				_bar->currMovement()->setCurFrame(_matched - 1);
		}
	}

	if (checkSequence() && !isBusy())
		openDoor();
}

}

// scene33_updateCursor (4145A0)
int scene33_updateCursor(int *cursor, int objectId, CObject *arg3) {
	// guard: the original reads the object without a test
	if (objectId == ANI_SC33_DOOR && arg3 && static_cast<AniObject *>(arg3)->getStaticsId() != ST_SC33_DR_CL)
		*cursor = PIC_CSR_BIG_9;

	return 0;
}

// scene33_handler (4145D0)
int scene33_handler(Command *cmd) {
	int result = 0;

	if (cmd->_cmd == kCmdMessage) {
		if (cmd->_messageNum == kMsgUpdate) {
			const Common::Rect &rc = g_ngi->_sceneRect;

			if (g_heroAni) {
				if (g_heroAni->getPos().x < rc.left + 200)
					g_ngi->_currentScene->_x = -300 - rc.left + g_heroAni->getPos().x;

				if (g_heroAni->getPos().x > rc.right - 200)
					g_ngi->_currentScene->_x = 300 - rc.right + g_heroAni->getPos().x;
			}

			result = 1;
			tihon_update(g_tihon);
			scene33_updateAleshaPriority();
			scene33_updateTihon();
		} else if (cmd->_messageNum == MSG_SHOW_MINISCREEN) {
			g_ngi->_modalObject = new Scene33Mini();
		}
	}

	if (cmd->_cmd == kCmdPostQueueHead) {
		const Common::Point pos = g_alesha->getPos();

		if (pos.x == 299 && pos.y == 494)
			scene33_openPassage(g_ngi->_currentScene);
	}

	if (cmd->_cmd == kCmdObjectInteraction && cmd->_x == ANI_SC33_DOOR && g_door->getStaticsId() == ST_SC33_DR_OP)
		g_doorOpened = 1;

	return result;
}

// scene33_initScene (414770)
void scene33_initScene(Scene *sc) {
	g_door = sc->findAniObjectById(ANI_SC33_DOOR, -1);
	g_beetle = sc->findAniObjectById(ANI_SC33_BEETLE, -1);
	g_soundDoor = sound_findById(SND_33_009);

	if (!(g_beetle->_flags & 4))
		scene33_openPassage(sc);

	scene33_updateQuestVar();
	g_doorOpened = 0;
	g_axeStarted = 0;

	MctlCompound *compound = getSc2MctlCompoundBySceneId(sc->_sceneId);
	Scene *current = g_ngi->_currentScene;

	g_ngi->_currentScene = sc;
	MctlCompound_getMotionController(compound, 1)->attachObject(g_tihonAni);
	g_ngi->_currentScene = current;

	tihon_setMotion(g_tihon, MctlCompound_getMotionController(compound, 1));
	tihon_setCellGrid(g_tihon, static_cast<MctlGrid *>(MctlCompound_getMotionController(compound, 0)));
	tihon_loadScenePositions(g_tihon, SC_33);
	g_tihon->_flag72 = 1;

	const Common::Point spot = tihon_getSpotForStatic(g_tihon, ST_TIH_SE);

	g_axeX = spot.x;
	g_axeY = spot.y;

	if (logicVar_get(kVar_Svyatogor) == 0)
		sound_playById(SND_33_035, 1, ANI_SC33_DOOR, -1);
}

} // End of namespace Popovich

} // End of namespace NGI

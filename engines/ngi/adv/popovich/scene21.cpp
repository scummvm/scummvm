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
#include "ngi/gfx.h"
#include "ngi/interaction.h"
#include "ngi/inventory.h"
#include "ngi/messages.h"
#include "ngi/modal.h"
#include "ngi/motion.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/popovich/popovich.h"
#include "ngi/adv/popovich/framework.h"
#include "ngi/adv/popovich/logicvars.h"
#include "ngi/adv/popovich/ui.h"

namespace NGI {

namespace Popovich {

namespace {

// ids of the authors (gameobj.h)
enum {
	SC_21 = 383,
	ANI_SC21_CANDLE = 414,
	MV_SC21_CANDLE = 415,
	ANI_SC21_SPOON = 436,
	ANI_SC21_MOUSE = 423,
	ANI_SC21_BASKET = 442,
	ANI_SC21_DOOR = 2370,
	ANI_SC21_MOUSE_MINI = 492,
	ANI_INV_MOUSE = 460,
	ANI_INV_NITKA = 463,
	ANI_INV_BASKET = 451,
	ANI_INV_MOUSENITKA = 479,
	ANI_INV_CELLKEY = 486,
	PIC_SC21_LIGHT1 = 694,
	PIC_SC21_LIGHT2 = 695,
	PIC_SC21_HOLE = 1129,
	PIC_SC21_LUK = 477,
	PIC_SC21_MINI_KEY = 491,
	PIC_SC21_MINI_GRID_BACK = 2493,
	PIC_SC21_MINI_PATCH = 2473,
	PIC_SC21_MINI_CLOSE_INACT = 2443,
	PIC_SC21_MINI_CLOSE_ACT = 2444,
	PIC_CSR_DEFAULT = 311,
	PIC_CSR_ITN = 312,
	PIC_CSR_BIG_6 = 7496,
	QU_SC21_ENTER = 398,
	QU_SC21_RETURN = 564,
	QU_SC21_RETURN_GOOD = 2181,
	QU_SC21_PUTBASKET = 1025,
	QU_SC21_MOUSERUN = 1130,
	QU_SC21_KEYTAKE = 496,
	QU_SC21_MINISCREEN = 497,
	QU_SC21_DIALOG1 = 1821,
	QU_SC21_FROM_LUK = 2174,
	ST_SC21_BASKETSTART = 1006,
	ST_SC21_MS_GOTCHA = 429,
	MV_SC21_MS_RUN = 424,
	MV_SC21_MS_RUNCLAC = 430,
	ST_AL_E = 347,
	ST_AL_LIFT_MOUSE = 388,
	ST_AL_LUK = 2172,
	ST_TH_SIT_3 = 402,
	MV_TIH_TALK_SIT = 404
};

// the objects of the scene (47EE40 to 47EE58)
AniObject *g_candle; // 47EE40
AniObject *g_spoon; // 47EE44
AniObject *g_mouse; // 47EE48
AniObject *g_basket; // 47EE4C
PictureObject *g_hole; // 47EE50
PictureObject *g_light1; // 47EE54
PictureObject *g_light2; // 47EE58

// flicker of the lights: base, amplitude, step, phase, random amplitude, period (47EE60..47EE88)
double g_flickerBase;
double g_flickerAmp;
double g_flickerStep;
double g_flickerPhase;
double g_flickerRandom;
int g_flickerPeriod;

int g_threadArmed; // 47EE90
int g_basketSelected; // 47EE94
int g_cellKeyClicked; // 47EE98
int g_cellKeyWithItem; // 47EE9C
uint g_mouseRunFrame; // 47EEA0
int g_keyScreenFlag = 1; // 47AFE8

// the picture of a texture as an image of the dialogs (Texture_getPixelData 42AE50)
void dibFromTexture(Texture *texture, DibImage &image) {
	const Bitmap *bitmap = texture->getPixelData();

	image._width = bitmap->_width;
	image._height = bitmap->_height;
	image._pixels.resize(bitmap->_width * bitmap->_height);

	for (int y = 0; y < bitmap->_height; y++) {
		for (int x = 0; x < bitmap->_width; x++) {
			const uint32 pixel = *reinterpret_cast<const uint32 *>(bitmap->_surface->getBasePtr(x, y));
			byte a, r, g, b;

			bitmap->_surface->format.colorToARGB(pixel, a, r, g, b);
			image._pixels[y * bitmap->_width + x] = b | (g << 8) | (r << 16) | (a << 24);
		}
	}
}

// the walk grid of the scene
void blockBasketCells(Scene *sc) {
	MctlCompound *compound = getSc2MctlCompoundBySceneId(sc->_sceneId);

	static_cast<MctlGrid *>(MctlCompound_getMotionController(compound, 0))->fillCells(17, 49, 19, 52, 1);
}

// scene21_keyScreen (vtable 47067C): the mini screen of the cell key, 0x20 bytes
class KeyScreen : public BaseModalObject {
public:
	// scene21_keyScreen_ctor (40F6B0)
	KeyScreen();
	// scene21_keyScreen_dtor (40F8B0)
	~KeyScreen() override;

	bool pollEvent() override { return true; }
	// scene21_keyScreen_handleMessage (40FBE0)
	bool handleMessage(Command *cmd) override;
	// scene21_keyScreen_init (40FB60)
	bool init(int counterdiff) override;
	// scene21_keyScreen_update (40FAA0)
	void update() override;
	void saveload() override {}

	// scene21_keyScreen_close (40FC40)
	void close();

private:
	PictureObject *_key; // +12
	AniObject *_mouse; // +16
	PopScene *_scene; // +20
	UiButton *_button; // +24
	int _closed; // +28
};

KeyScreen::KeyScreen() {
	Scene *sc21 = g_ngi->findScene(SC_21);

	_key = sc21->findPictureObjectById(PIC_SC21_MINI_KEY, 0);
	_mouse = g_ngi->findScene(SC_21)->findAniObjectById(ANI_SC21_MOUSE_MINI, -1);
	_scene = new PopScene();
	_scene->addStaticAni(_mouse, true);
	_scene->Background::addPicture(_key);

	PictureObject *close = g_ngi->findScene(SC_21)->findPictureObjectById(PIC_SC21_MINI_CLOSE_INACT, 0);

	_scene->Background::addPicture(close);
	close->setFlags(close->_flags | 4);

	_scene->Background::addPicture(g_ngi->findScene(SC_21)->findPictureObjectById(PIC_SC21_MINI_CLOSE_ACT, 0));

	PictureObject *patch = g_ngi->findScene(SC_21)->findPictureObjectById(PIC_SC21_MINI_PATCH, 0);

	patch->setFlags(patch->_flags | 4);
	_scene->Background::addPicture(patch);

	DibImage backdrop;

	dibFromTexture(g_ngi->findScene(SC_21)->findPictureObjectById(PIC_SC21_MINI_GRID_BACK, 0)->_picture, backdrop);
	menu_makeBackdrop(_scene, &backdrop);

	if (g_cellKeyWithItem) {
		_button = nullptr;
	} else {
		_button = new UiButton(_scene, PIC_SC21_MINI_CLOSE_ACT, PIC_SC21_MINI_CLOSE_ACT);
		_button->setEnabled(1);
	}

	_mouse->_movements[0]->load();

	_closed = 0;
}

KeyScreen::~KeyScreen() {
	_mouse->_movements[0]->unload();

	if (_button) {
		delete _button;
		_button = nullptr;
	}

	// the objects belong to SC_21, the scene of the mini screen only lists them
	_scene->_aniObjects.clear();
	_scene->_renderableAnis.clear();
	_scene->_pictureObjects.clear();
	delete _scene;

	_key = nullptr;
	_mouse = nullptr;

	if (g_alesha->_messageQueueId <= 0) {
		MessageQueue *queue;

		if (g_keyScreenFlag) {
			queue = g_ngi->_currentScene->findMessageQueue(QU_SC21_DIALOG1);
			g_tihonAni->setStatic(ST_TH_SIT_3);
			g_tihonAni->show1(200, 425, MV_TIH_TALK_SIT, 0);
		} else {
			queue = g_ngi->_currentScene->findMessageQueue(QU_SC21_FROM_LUK);
		}

		if (queue) {
			g_alesha->setFlags(g_alesha->_flags | 0x100);

			MessageQueue *copy = new MessageQueue(queue, 0, 0);
			Command *cmd = new Command(g_alesha->_id, kCmdSetFlags, 256, 0, 0, 0, 1, 0, 0, 0);

			cmd->_excFlags |= 3;
			cmd->_z = 256;
			cmd->_messageNum = 0;
			copy->addCommandToEnd(cmd);
			copy->setFlags(copy->getFlags() | 1);

			if (!copy->run(nullptr))
				delete copy;
		}
	}
}

void KeyScreen::close() {
	if (!(_mouse->_flags & 4)) {
		for (uint i = 0; i < _scene->_pictureObjects.size(); i++)
			_scene->_pictureObjects[i]->setFlags(_scene->_pictureObjects[i]->_flags & 0xFFFB);

		_mouse->hide();
		_closed = 1;
	}
}

bool KeyScreen::handleMessage(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return false;

	switch (cmd->_messageNum) {
	case kMsgLButtonDown:
		if (_button)
			_button->onLeftDown();

		return false;
	case kMsgRButtonDown2004:
	case PIC_SC21_MINI_CLOSE_ACT:
		close();

		return true;
	case kMsgKeyDown:
		if (cmd->_param == 27) {
			close();

			return true;
		}

		return false;
	default:
		return false;
	}
}

bool KeyScreen::init(int counterdiff) {
	if (_closed)
		return false;

	g_ngi->_cursorId = PIC_CSR_DEFAULT;
	_scene->update(g_frameMs);

	if (g_cellKeyWithItem) {
		runQueueByIdWithAni(nullptr, QU_SC21_MINISCREEN, 0);
		g_cellKeyWithItem = 0;
	}

	if (_button)
		_button->updateHover();

	g_ngi->setCursor(g_ngi->_cursorId);

	return true;
}

void KeyScreen::update() {
	Movement *movement = _mouse->currMovement();

	if (movement && movement->_curFrame == 8) {
		if (g_keyScreenFlag) {
			_key->setFlags(_key->_flags & 0xFFFB);
			g_keyScreenFlag = 0;
		}
	} else if (g_keyScreenFlag) {
		_key->setFlags(_key->_flags | 4);
	}

	_scene->draw();

	if (_button)
		_button->draw();

	if (movement) {
		const int frames = movement->_currMovement ? movement->_currMovement->_phases.size() : movement->_phases.size();

		if (movement->_curFrame == frames - 1 && !g_keyScreenFlag) {
			_mouse->stopMovement();
			_mouse->hide();
			close();
		}
	}
}

// the walk of Alesha puts the basket
void putBasket() {
	if (!g_basketSelected)
		return;

	MctlCompound *compound = getSc2MctlCompoundBySceneId(g_ngi->_currentScene->_sceneId);
	MessageQueue *queue = MctlCompound_startMove(compound, g_alesha, 558, 513, 1, ST_AL_E);

	if (!queue)
		return;

	Command *cmd = new Command();

	cmd->_cmd = kCmdQueue;
	cmd->_messageNum = QU_SC21_PUTBASKET;
	cmd->_wait = 1;
	queue->addCommandToEnd(cmd);
	queue->setFlags(queue->getFlags() | 1);
	runQueueByIdWithAni(nullptr, queue->_listId, 0);

	static_cast<MctlGrid *>(MctlCompound_getMotionController(compound, 0))->fillCells(17, 49, 19, 52, 1);
}

// the z of Alesha, the mouse, the basket and the hole
void updateZ() {
	if (g_alesha->pivotX() < 500) {
		g_alesha->_z = 0;
		g_hole->_z = 9;
		g_basket->_z = 20;
		g_mouse->_z = 10;

		return;
	}

	g_hole->_z = 40;

	const int basketY = g_basket->getPosY() + static_cast<int>(g_basket->getFullSize().y) / 2;
	const int aleshaY = g_alesha->getPosY() + static_cast<int>(g_alesha->getFullSize().y) / 2;
	const int aleshaZ = aleshaY <= basketY ? 20 : 10;
	const int basketZ = aleshaY <= basketY ? 10 : 20;

	if (g_mouse->_flags & 4) {
		Movement *movement = g_mouse->currMovement();

		if (movement) {
			int limit = 0;

			if (movement->_id == MV_SC21_MS_RUN)
				limit = 18;
			else if (movement->_id == MV_SC21_MS_RUNCLAC)
				limit = 25;

			if (limit)
				g_mouse->_z = movement->_curFrame >= limit ? 30 : 5;
		}
	}

	g_alesha->_z = aleshaZ;
	g_basket->_z = basketZ;
}

// the mouse runs while Alesha is at the left of the scene
void mouseLogic() {
	Statics *statics = g_mouse->currStatics();
	const int mouseStatic = statics ? statics->_id : 0;

	if (g_alesha->pivotX() <= 400) {
		g_ngi->_behaviorManager->enableAllQueuesForAni(g_basket, 1);

		if (!(g_basket->_flags & 4) && !g_mouse->currMovement() && g_ngi->_updateTicks - g_mouseRunFrame > 350 && mouseStatic != ST_SC21_MS_GOTCHA) {
			g_mouseRunFrame = g_ngi->_updateTicks;
			runQueueByIdWithAni(nullptr, QU_SC21_MOUSERUN, 0);
		}
	} else {
		g_ngi->_behaviorManager->enableAllQueuesForAni(g_basket, 0);
	}
}

// the thread and the mouse of the inventory join, the basket is selected
void checkSelectedItem() {
	Inventory2 *inventory = getGameLoaderInventory();

	if (static_cast<uint16>(inventory->getSelectedItemId()) == ANI_INV_NITKA) {
		g_threadArmed = 1;
	} else if (!g_threadArmed) {
		g_basketSelected = static_cast<uint16>(inventory->getSelectedItemId()) == ANI_INV_BASKET;

		return;
	}

	if (static_cast<uint16>(inventory->getSelectedItemId()) == ANI_INV_MOUSE) {
		inventory_joinItems(ANI_INV_NITKA, ANI_INV_MOUSE, ANI_INV_MOUSENITKA);
		g_threadArmed = 0;
	} else if (g_threadArmed && static_cast<uint16>(inventory->getSelectedItemId()) != ANI_INV_NITKA) {
		g_threadArmed = 0;
	}

	g_basketSelected = static_cast<uint16>(inventory->getSelectedItemId()) == ANI_INV_BASKET;
}

// the click on the cell key opens the mini screen when Alesha stands right
void checkCellKeyTrigger() {
	if (!g_cellKeyClicked)
		return;

	if (g_cellKeyWithItem) {
		if (g_alesha->currStatics() && g_alesha->getStaticsId() == ST_AL_LIFT_MOUSE) {
			g_keyScreenFlag = 1;
			g_ngi->_modalObject = new KeyScreen();
			g_cellKeyClicked = 0;
			g_mouse->_flags &= ~0x80;
			runQueueByIdWithAni(nullptr, QU_SC21_KEYTAKE, 0);
		}
	} else if (!g_alesha->currMovement()) {
		if (g_alesha->getStaticsId() == ST_AL_LUK) {
			g_keyScreenFlag = getGameLoaderInventory()->getCountItemsWithId(ANI_INV_CELLKEY) == 0;
			g_ngi->_modalObject = new KeyScreen();
			g_cellKeyClicked = 0;
		}
	}
}

} // End of anonymous namespace

// scene21_initScene (40F440)
void scene21_initScene(Scene *sc, const Entrance &entrance) {
	g_light1 = sc->findPictureObjectById(PIC_SC21_LIGHT1, 0);
	g_light2 = sc->findPictureObjectById(PIC_SC21_LIGHT2, 0);
	g_flickerBase = 180.0;
	g_flickerAmp = 35.0;
	g_flickerStep = 0.8;
	g_flickerPhase = 0.0;
	g_flickerRandom = 3.0;
	g_flickerPeriod = 4;
	g_spoon = sc->findAniObjectById(ANI_SC21_SPOON, -1);
	g_candle = sc->findAniObjectById(ANI_SC21_CANDLE, -1);
	g_mouse = sc->findAniObjectById(ANI_SC21_MOUSE, -1);
	g_basket = sc->findAniObjectById(ANI_SC21_BASKET, -1);
	g_ngi->findScene(SC_21);
	g_hole = sc->findPictureObjectById(PIC_SC21_HOLE, 0);
	g_candle->startAnimEx(MV_SC21_CANDLE, 10, -1, -1);

	// unusedSceneDy (4809AC) = -80 is written and never read

	const int hidden[] = { PIC_SC21_MINI_KEY, PIC_SC21_MINI_GRID_BACK, PIC_SC21_MINI_PATCH, PIC_SC21_MINI_CLOSE_INACT, PIC_SC21_MINI_CLOSE_ACT };

	for (uint i = 0; i < ARRAYSIZE(hidden); i++) {
		PictureObject *picture = sc->findPictureObjectById(hidden[i], 0);

		picture->setFlags(picture->_flags & 0xFFFB);
	}

	blockBasketCells(sc);

	Entrance &entry = const_cast<Entrance &>(entrance);
	bool returnGood = true;

	if (entry._id == QU_SC21_ENTER) {
		if (!logicVar_get(kVar_Okoshko)) {
			entry._queueId = QU_SC21_ENTER;
			returnGood = false;
		}
	} else if (entry._id != QU_SC21_RETURN) {
		returnGood = false;
	} else if (logicVar_get(kVar_Strazhnik) == 2) {
		entry._queueId = QU_SC21_RETURN;
		returnGood = false;
	}

	if (returnGood)
		entry._queueId = QU_SC21_RETURN_GOOD;

	if (!logicVar_get(kVar_Okoshko))
		logicVar_set(kVar_Okoshko, 1);

	if (!logicVar_get(kVar_Matrac))
		logicVar_set(kVar_Matrac, 1);
}

// sceneHandler21 (40F370)
int sceneHandler21(Command *cmd) {
	if (cmd->_cmd == kCmdObjectInteraction && cmd->_x == PIC_SC21_LUK) {
		g_cellKeyClicked = 1;
		g_cellKeyWithItem = cmd->_invId != 0;
	}

	if (cmd->_cmd != kCmdMessage)
		return 0;

	if (cmd->_messageNum == kMsgLButtonDown) {
		putBasket();

		return 0;
	}

	if (cmd->_messageNum != kMsgUpdate)
		return 0;

	if (logicVar_get(kVar_Strazhnik) == 3)
		logicVar_set(kVar_Okoshko, 4);

	mouseLogic();
	checkSelectedItem();
	updateZ();
	checkCellKeyTrigger();

	return 0;
}

// scene21_cursorCallback (40F310): the result is not read
int scene21_cursorCallback(int *cursor, int objectId, CObject *arg3) {
	if (g_basketSelected) {
		*cursor = PIC_CSR_ITN;
	} else if (objectId == ANI_SC21_DOOR) {
		if (logicVar_get(kVar_Alesha) == 2 && !getGameLoaderInventory()->getSelectedItemId())
			*cursor = PIC_CSR_BIG_6;
	}

	return 0;
}

// scene21_flickerLights (40EDA0), the thunk j_scene21_flickerLights is 40F360
void scene21_flickerLights() {
	const byte alpha = static_cast<byte>(static_cast<int>(sin(g_flickerPhase) * g_flickerAmp + g_flickerBase));

	g_flickerPhase = g_flickerStep + g_flickerPhase;

	if (!(g_ngi->_updateTicks % static_cast<uint>(g_flickerPeriod)))
		g_flickerPhase = static_cast<double>(g_ngi->_rnd.getRandomNumber(32767)) * g_flickerRandom * 0.00003051850947599719 + g_flickerPhase;

	if (g_flickerPhase > 6.28)
		g_flickerPhase = g_flickerPhase - 6.28;

	if (g_light1->_picture)
		g_light1->_picture->setAlpha(alpha);

	if (g_light2->_picture)
		g_light2->_picture->setAlpha(alpha);
}

} // End of namespace Popovich

} // End of namespace NGI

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
	SC_37 = 313,
	ANI_SC37_BAB = 314,
	ANI_ALESHA = 317,
	MV_SC37_BAB_TOLCHET = 367,
	ST_SC37_BAB_TEST = 368,
	MV_SC37_BAB_TEST = 369,
	MV_SC37_BAB_BLUET = 372,
	ANI_TIHON = 400,
	MSG_SHOW_MINISCREEN = 608,
	MV_SC37_BAB_RUN = 1001,
	MV_SC37_BAB_HIC = 1002,
	MV_SC37_BAB_TOKOTEL = 1004,
	MV_SC37_BAB_TOTABLE = 1007,
	ST_SC37_BAB_ENDGO = 1008,
	ST_SC37_BAB_TOLCHET = 1009,
	MV_SC37_BAB_TLCHSTRT = 1011,
	MV_SC37_BAB_TLCHEND = 1012,
	MV_SC37_BAB_THROUT = 1013,
	MV_SC37_BAB_RETURN = 1015,
	ANI_SC37_FIRE = 1016,
	MV_SC37_FIRE = 1017,
	PIC_SC37_LIGHT1 = 1022,
	PIC_SC37_LIGHT2 = 1023,
	PIC_SC37_LIGHT3 = 1024,
	ANI_SC37_STUPKA = 1027,
	MV_SC37_STUPKA = 1029,
	ANI_SC37_PLOSHKA = 1031,
	ANI_SC37_POTION1 = 1034,
	ANI_SC37_POTION2 = 1035,
	ANI_SC37_POTION3 = 1036,
	ANI_SC37_POTION4 = 1037,
	ANI_SC37_POTION5 = 1038,
	ST_TIH_S = 1056,
	MV_TIH_TAKE_HAT = 1057,
	MV_TIH_TAKE_HAT_FAILED = 1058,
	ST_TIH_HAP = 1059,
	MV_TIH_POWDER = 1060,
	SC_INV = 1065,
	MV_TIH_GO_W = 1108,
	ANI_INV_POTION1 = 1169,
	ANI_INV_POTION2 = 1172,
	ANI_INV_POTION3 = 1175,
	ANI_INV_POTION4 = 1178,
	ANI_INV_POTION5 = 1181,
	ANI_INV_PLOSHKA = 1189,
	QU_SC37_BAB_TO_KOTEL = 1197,
	ANI_INV_HAT = 1198,
	QU_SC37_BAB_TEST = 1202,
	QU_SC37_BAB_HIC = 1203,
	QU_SC37_BAB_BLUET = 1204,
	QU_SC37_BAB_THROUT = 1214,
	ANI_SC37_MINI_BOOK = 1215,
	MV_SC37_MINI_BOOK12 = 1216,
	ST_SC37_MINI_BOOK1 = 1217,
	ST_SC37_MINI_BOOK2 = 1218,
	MV_SC37_MINI_BOOK21 = 1219,
	MV_SC37_MINI_BOOK23 = 1220,
	ST_SC37_MINI_BOOK3 = 1221,
	MV_SC37_MINI_BOOK32 = 1223,
	MSG_TIHON_OUT = 1264,
	QU_SC37_TIH_TAKE_HAT = 2301,
	PIC_SC37_MINI_CLOSE_INACT = 2447,
	PIC_SC37_MINI_CLOSE_ACT = 2448,
	ANI_INV_PLOSHKA_1 = 2451,
	ANI_INV_PLOSHKA_2 = 2452,
	ANI_INV_PLOSHKA_INCORRECT = 2453,
	ANI_INV_PLOSHKA_CORRECT = 2454,
	PIC_INV_PLOSHKA_DESC_MIX = 2494,
	PIC_INV_PLOSHKA_DESC_KOSA = 2495,
	PIC_INV_PLOSHKA_DESC_KASCHEY = 2496,
	MSG_BAB_HIC = 6659
	// consts end
};

const int kIngredients = 5;

// kIngredientItems (470820): inventory items of the five ingredients
// kIngredientAnis (47082C): their animations
const uint16 kIngredientItems[kIngredients] = {
	ANI_INV_POTION1, ANI_INV_POTION2, ANI_INV_POTION3, ANI_INV_POTION4, ANI_INV_POTION5
};
const uint16 kIngredientAnis[kIngredients] = {
	ANI_SC37_POTION1, ANI_SC37_POTION2, ANI_SC37_POTION3, ANI_SC37_POTION4, ANI_SC37_POTION5
};

// kIngredientBits (470838): the bit of every ingredient in the mask of the dish
const int kIngredientBits[kIngredients] = { 1, 2, 4, 8, 0x10 };

// scene37_initPointTable (415EE0): the point that Tihon walks to (307, 471)
const int kSpotX = 307;
const int kSpotY = 471;

// scene37_initPrioritySlope (415F10): g_prioritySlope (47F3BC)
const float g_prioritySlope = static_cast<float>((400.0 - 500.0) / (650.0 - 400.0));

PictureObject *g_light1; // 47F3C8
PictureObject *g_light2; // 47F3CC
PictureObject *g_light3; // 47F3D0
double g_lightBase1; // 47F3D8
double g_lightAmplitude1; // 47F3E0
double g_lightBase2; // 47F3E8
double g_lightAmplitude2; // 47F3F0
double g_lightBase3; // 47F3F8
double g_lightAmplitude3; // 47F400
double g_lightStep; // 47F408
double g_lightPhase; // 47F410
double g_lightJump; // 47F418
int g_lightPeriod; // 47F420
AniObject *g_fire; // 47F424
AniObject *g_baba; // 47F428
AniObject *g_stupka; // 47F42C
PSound *g_varAnim5; // 47F430, never written
PSound *g_varAnim4; // 47F434, never written
PSound *g_varAnim2; // 47F438, never written
int g_dishMask; // 47F3A0
int g_dishCount; // 47F3A4
uint16 g_lastIngredient; // 47F3A8
int g_tihonOut; // 47F3AC
int g_tihonWalking; // 47F3B0
int g_idleReset; // 47F3B4
int g_idleTimer; // 47F3B8

// Scene_runQueueByIdWithAni (404000): a copy of the queue of the current scene runs
bool Scene_runQueueByIdWithAni(int queueId, int flags) {
	return Horse::runQueueCopy(queueId, flags);
}

// scene37_startVarAnim (415F40)
void scene37_startVarAnim() {
	PSound *object = nullptr;

	switch (logicVar_get(kVar_BabaYaga)) {
	case 2:
		object = g_varAnim2;
		break;
	case 4:
		object = g_varAnim4;
		break;
	case 5:
		object = g_varAnim5;
		break;
	default:
		return;
	}

	// guard: the three objects are never set, the original calls through a null pointer
	if (object)
		object->play(0, 0, -1);
}

// scene37_flickerLights (415F90)
void scene37_flickerLights() {
	const double phase = sin(g_lightPhase);
	const int alpha1 = static_cast<int>(phase * g_lightAmplitude1 + g_lightBase1);
	const int alpha2 = static_cast<int>(phase * g_lightAmplitude2 + g_lightBase2);
	const int alpha3 = static_cast<int>(phase * g_lightAmplitude3 + g_lightBase3);

	g_lightPhase = g_lightStep + g_lightPhase;

	if (!(static_cast<uint>(g_ngi->_updateTicks) % static_cast<uint>(g_lightPeriod)))
		g_lightPhase = static_cast<double>(g_ngi->_rnd.getRandomNumber(32767)) * g_lightJump * 0.00003051850947599719 + g_lightPhase;

	if (g_lightPhase > 6.28)
		g_lightPhase = g_lightPhase - 6.28;

	if (settings_getDetailLevel() != 1 && g_light1->_picture)
		g_light1->_picture->setAlpha(static_cast<byte>(alpha1));

	if (g_light2->_picture)
		g_light2->_picture->setAlpha(static_cast<byte>(alpha2));

	if (g_light3->_picture)
		g_light3->_picture->setAlpha(static_cast<byte>(alpha3));
}

// scene37_isTihonGoingToSpot (416090)
bool scene37_isTihonGoingToSpot() {
	bool goes = false;
	bool walks = false;
	MessageQueue *queue = g_tihonAni->getMessageQueue();

	if (!queue || queue->getCount() == 0)
		return false;

	for (uint i = 0; i < queue->getCount(); i++) {
		Command *cmd = queue->getCommandByIndex(i);

		if (cmd->_cmd == kCmdSetStatic && cmd->_parentId == ANI_TIHON && cmd->_messageNum == ST_TIH_S)
			goes = true;
		else if (cmd->_cmd == kCmdShow && cmd->_parentId == ANI_TIHON && cmd->_x == kSpotX && cmd->_y == kSpotY)
			walks = true;
	}

	return goes && walks;
}

// scene37_updateAlchemyDish (416150)
void scene37_updateAlchemyDish() {
	Inventory2 *inventory = getGameLoaderInventory();
	int index = 0;

	for (int i = 0; i < kIngredients; i++) {
		if (inventory->getSelectedItemId() == kIngredientItems[i])
			g_lastIngredient = inventory->getSelectedItemId();

		if (g_lastIngredient == kIngredientItems[i])
			index = i;
	}

	if (g_lastIngredient == 0)
		return;

	const int selected = inventory->getSelectedItemId();

	if (selected == ANI_INV_PLOSHKA) {
		g_dishMask |= kIngredientBits[index];
		inventory_joinItems(ANI_INV_PLOSHKA, 0, ANI_INV_PLOSHKA_1);
		logicVar_set(kVar_Ploshka, 2);
		g_dishCount++;
		return;
	}

	if (g_lastIngredient == 0)
		return;

	if (selected == ANI_INV_PLOSHKA_1) {
		const int bit = kIngredientBits[index];

		if (!(g_dishMask & bit)) {
			g_dishMask |= bit;
			inventory_joinItems(ANI_INV_PLOSHKA_1, 0, ANI_INV_PLOSHKA_2);
			g_dishCount++;
		}

		return;
	}

	if (g_lastIngredient == 0)
		return;

	if (selected == ANI_INV_PLOSHKA_2) {
		const int bit = kIngredientBits[index];

		if (!(g_dishMask & bit)) {
			g_dishMask |= bit;
			g_dishCount++;

			int result = 2;

			inventory->setItemCursorPicture(ANI_INV_PLOSHKA_INCORRECT, PIC_INV_PLOSHKA_DESC_MIX);

			if ((g_dishMask & 1) && (g_dishMask & 8) && (g_dishMask & 4)) {
				result = 4;
				inventory->setItemCursorPicture(ANI_INV_PLOSHKA_INCORRECT, PIC_INV_PLOSHKA_DESC_KASCHEY);
			} else if ((g_dishMask & 2) && (g_dishMask & 8) && (g_dishMask & 4)) {
				result = 3;
			} else if ((g_dishMask & 1) && (g_dishMask & 0x10) && (g_dishMask & 2)) {
				result = 5;
				inventory->setItemCursorPicture(ANI_INV_PLOSHKA_INCORRECT, PIC_INV_PLOSHKA_DESC_KOSA);
			}

			inventory_joinItems(ANI_INV_PLOSHKA_2, 0, (result == 3) + ANI_INV_PLOSHKA_INCORRECT);
			logicVar_set(kVar_Ploshka, result);
		}

		return;
	}

	if (g_lastIngredient == 0)
		return;

	for (int i = 0; i < kIngredients; i++) {
		if (inventory->getSelectedItemId() == kIngredientItems[i])
			return;
	}

	g_lastIngredient = 0;
}

// scene37_updateTihonPriority (4163A0)
void scene37_updateTihonPriority() {
	Movement *movement = g_tihonAni->currMovement();
	const int movementId = movement ? movement->_id : 0;

	if (g_tihonOut) {
		if (movementId == MV_TIH_GO_W) {
			if (movement->_curFrame > 4)
				g_tihonAni->_z = 500;

			if (movement->_curFrame > 6)
				g_ngi->_gameLoader->preloadScene(SC_37, 313);
		}

		return;
	}

	if (movementId == MV_TIH_POWDER) {
		g_dishCount = 0;
		g_dishMask = 0;

		const Common::String name("\xC0\xEB\xF5\xE8\xEC\xE8\xF7\xE5\xF1\xEA\xE0\xFF \xEF\xEB\xEE\xF8\xEA\xE0"); // Алхимическая плошка

		findScene(SC_INV)->findAniObjectById(ANI_INV_PLOSHKA, -1)->_title = name;
	} else if (movementId == MV_TIH_TAKE_HAT) {
		const Movement *reference = movement->_currMovement;
		const int phases = reference ? reference->_phases.size() : movement->_phases.size();

		if (movement->_curFrame >= phases - 1)
			g_tihonAni->_z = 13;
		else
			g_tihonAni->_z = 5;

		return;
	}

	if (g_tihonAni->getPosX() >= 400 || g_baba->getPosX() >= 400) {
		if (g_tihonAni->getPosX() >= 400) {
			const Common::Point pos = g_tihonAni->getPos();
			const double x = pos.x;

			if (x < 400.0 || x > 650.0)
				g_tihonAni->_z = 20;
			else if (((double)pos.y - 500.0) / (x - 400.0) >= g_prioritySlope)
				g_tihonAni->_z = 14;
			else
				g_tihonAni->_z = 20;
		} else {
			g_tihonAni->_z = 20;
		}

		return;
	}

	Movement *babaMovement = g_baba->currMovement();
	int babaMovementId = 0;

	if (babaMovement)
		babaMovementId = babaMovement->_id;

	// guard: the original reads the frame of the movement without a test
	const int babaFrame = babaMovement ? babaMovement->_curFrame : 0;
	const int tihonBottom = g_tihonAni->getPos().y + static_cast<int>(g_tihonAni->getFullSize().y) / 2;
	int babaBottom = static_cast<int>(g_baba->getFullSize().y) / 2 + g_baba->getPos().y;

	if (babaMovementId == MV_SC37_BAB_RUN) {
		if (babaFrame > 34)
			babaBottom -= 48;
	} else if (babaMovementId == MV_SC37_BAB_BLUET) {
		babaBottom -= 40;
	} else if (babaMovementId == MV_SC37_BAB_RETURN && babaFrame < 20) {
		babaBottom -= 30;
	}

	bool below = tihonBottom < babaBottom;
	int priority = static_cast<int>(g_tihonAni->_z);
	const int babaPriority = static_cast<int>(g_baba->_z);

	if (tihonBottom > babaBottom) {
		if (priority >= babaPriority) {
			g_tihonAni->_z = babaPriority - 2;
			return;
		}

		below = tihonBottom < babaBottom;
	}

	if (below && priority <= babaPriority)
		priority = babaPriority + 2;

	g_tihonAni->_z = priority;
}

// scene37_updateBab (4166E0)
void scene37_updateBab() {
	if (g_idleReset)
		g_idleTimer = g_ngi->_updateTicks;

	const uint idle = g_ngi->_updateTicks - g_idleTimer;
	Movement *babaMovement = g_baba->currMovement();
	const int babaMovementId = babaMovement ? babaMovement->_id : 0;
	const int babaStatics = g_baba->getStaticsId();
	Movement *tihonMovement = g_tihonAni->currMovement();
	const int tihonStatics = g_tihonAni->getStaticsId();
	const int tihonMovementId = tihonMovement ? tihonMovement->_id : 0;

	if (scene37_isTihonGoingToSpot() || g_tihonWalking) {
		if (babaStatics == ST_SC37_BAB_TOLCHET)
			g_idleTimer = g_ngi->_updateTicks;

		if (babaMovementId == MV_SC37_BAB_TLCHEND) {
			if (babaMovement->_curFrame > 6) {
				g_baba->stopMovement();
				g_baba->show1(466, 482, MV_SC37_BAB_TLCHSTRT, 0);
				g_stupka->show1(428, 491, MV_SC37_STUPKA, 0);
				g_baba->_z = 15;
				g_baba->startMovement(MV_SC37_BAB_TLCHSTRT, 300, -1);
			}
		} else if (babaMovementId == MV_SC37_BAB_TOKOTEL) {
			if (babaMovement->_curFrame < 18)
				g_tihonWalking = 1;

			if (babaMovement->_curFrame == 18) {
				g_baba->stopMovement();
				g_baba->show1(583, 425, MV_SC37_BAB_TOTABLE, 0);
				g_baba->startMovement(MV_SC37_BAB_TOTABLE, 200, -1);
				g_tihonWalking = 0;
			}
		}
	}

	if ((tihonMovementId == MV_TIH_TAKE_HAT_FAILED || tihonStatics == ST_TIH_HAP) && (g_tihonAni->_flags & 4)
			&& (babaStatics == ST_SC37_BAB_TOLCHET || babaStatics == ST_SC37_BAB_ENDGO)) {
		g_baba->stopMovement();
		Scene_runQueueByIdWithAni(QU_SC37_BAB_THROUT, 0);
		g_ngi->_gameLoader->_heroId = ANI_ALESHA;
	}

	if (babaMovementId == MV_SC37_BAB_THROUT && babaMovement->_curFrame == 4)
		g_tihonAni->stopMovement();

	bool skipSwitch = false;
	bool resetBoiler = false;

	if (babaStatics == ST_SC37_BAB_TOLCHET) {
		if (babaMovementId == 0) {
			if (idle >= 200) {
				Scene_runQueueByIdWithAni(QU_SC37_BAB_TO_KOTEL, 0);
				g_idleTimer = g_ngi->_updateTicks;
				g_idleReset = 1;
			} else {
				g_baba->startMovement(MV_SC37_BAB_TOLCHET, 200, -1);
				g_idleReset = 0;
			}

			skipSwitch = true;
		}
	} else if (babaStatics == ST_SC37_BAB_ENDGO) {
		if (!g_baba->getMessageQueue() && babaMovementId == 0) {
			g_baba->startMovement(MV_SC37_BAB_TLCHSTRT, 300, -1);
			skipSwitch = true;
		}
	} else if (babaStatics == ST_SC37_BAB_TEST && babaMovementId == 0) {
		const int state = logicVar_get(kVar_BabaYaga) - 1;

		if (state != 0) {
			if (state == 2) {
				Scene_runQueueByIdWithAni(QU_SC37_BAB_BLUET, 0);

				if (static_cast<uint>(logicVar_get(kVar_Cygan)) < 4) {
					if (getGameLoaderInventory()->getCountItemsWithId(ANI_INV_HAT) == 0)
						logicVar_set(kVar_Sunduk, 2);
				}

				if (tihonStatics == ST_TIH_HAP || tihonMovementId == MV_TIH_TAKE_HAT_FAILED) {
					g_tihonAni->stopMovement();

					Command *cmd = new Command();

					cmd->_cmd = kCmdQueue;
					cmd->_messageNum = QU_SC37_TIH_TAKE_HAT;
					cmd->_wait = 1;
					cmd->postMessage();
				}
			} else {
				Scene_runQueueByIdWithAni(QU_SC37_BAB_HIC, 0);
			}
		} else {
			Scene_runQueueByIdWithAni(QU_SC37_BAB_TEST, 0);
		}

		logicVar_set(kVar_BabaYaga, 1);
		logicVar_set(kVar_Kotel, logicVar_get(kVar_Ploshka));
		skipSwitch = true;
	}

	if (!skipSwitch) {
		if (babaMovementId == MV_SC37_BAB_RETURN) {
			if (static_cast<uint>(logicVar_get(kVar_Cygan)) >= 4 || getGameLoaderInventory()->getCountItemsWithId(ANI_INV_HAT) != 0)
				logicVar_set(kVar_Sunduk, 3);
			else
				logicVar_set(kVar_Sunduk, 1);
		} else if (babaMovementId == MV_SC37_BAB_TOKOTEL || babaMovementId == MV_SC37_BAB_TEST || babaMovementId == MV_SC37_BAB_HIC) {
			resetBoiler = true;
		}
	}

	if (resetBoiler)
		logicVar_set(kVar_Kotel, 0);
	else if (logicVar_get(kVar_BabaYaga) == 1)
		logicVar_set(kVar_Kotel, logicVar_get(kVar_Ploshka));
	else
		logicVar_set(kVar_Kotel, 0);

	if (babaMovementId == 0)
		return;

	switch (babaMovementId) {
	case MV_SC37_BAB_TLCHSTRT:
		if (babaMovement->_curFrame == 4)
			g_baba->_z = 6;
		break;
	case MV_SC37_BAB_TLCHEND:
		if (babaMovement->_curFrame == 7)
			g_baba->_z = 15;
		break;
	case MV_SC37_BAB_THROUT:
		if (babaMovement->_curFrame == 25)
			g_baba->_z = 6;
		break;
	case MV_SC37_BAB_RETURN:
		if (babaMovement->_curFrame == 31)
			g_baba->_z = 6;
		break;
	default:
		break;
	}
}

// scene37_removeAlchemyItems (416D90)
void scene37_removeAlchemyItems() {
	Inventory2 *inventory = getGameLoaderInventory();
	static const int kDishItems[] = { ANI_INV_PLOSHKA_1, ANI_INV_PLOSHKA_2, ANI_INV_PLOSHKA_INCORRECT, ANI_INV_PLOSHKA_CORRECT, ANI_INV_PLOSHKA };

	for (int i = 0; i < 5; i++) {
		if (inventory->getCountItemsWithId(kDishItems[i]) != 0) {
			inventory->removeItem(kDishItems[i], 1);
			break;
		}
	}

	for (int i = 0; i < kIngredients; i++) {
		if (inventory->getCountItemsWithId(kIngredientItems[i]) != 0)
			inventory->removeItem(kIngredientItems[i], 1);
	}

	inventory->recalcItemPos();
}

// scene37_syncInventory (417110)
void scene37_syncInventory(Scene *scene) {
	Inventory2 *inventory = getGameLoaderInventory();

	for (int i = 0; i < kIngredients; i++) {
		AniObject *ani = scene->findAniObjectById(kIngredientAnis[i], -1);

		if (ani && !(ani->_flags & 4) && inventory->getCountItemsWithId(kIngredientItems[i]) == 0)
			inventory->addItem(kIngredientItems[i], 1);
	}

	AniObject *dish = scene->findAniObjectById(ANI_SC37_PLOSHKA, -1);

	if (dish && !(dish->_flags & 4) && inventory->getCountItemsWithId(ANI_INV_PLOSHKA) == 0)
		inventory->addItem(ANI_INV_PLOSHKA, 1);

	inventory->recalcItemPos();
}

// the book modal (vtable 47084C): its own scene holds the book and the close picture
class Scene37Mini : public BaseModalObject {
public:
	// scene37Mini_ctor (4171C0)
	Scene37Mini();
	// scene37Mini_dtor (417330) with the deleting dtor 417310
	~Scene37Mini() override;

	bool pollEvent() override { return false; }
	// scene37Mini_handleMessage (4175B0)
	bool handleMessage(Command *cmd) override;
	// scene37Mini_init (417410)
	bool init(int counterdiff) override;
	// scene37Mini_update (4173E0)
	void update() override;
	void saveload() override {}

	bool isPageHot();
	void turnPage();
	void close();

	AniObject *_book = nullptr; // +8
	PopScene *_scene = nullptr; // +12
	UiButton *_closeButton = nullptr; // +16
};

// scene37Mini_ctor (4171C0)
Scene37Mini::Scene37Mini() {
	Scene *current = g_ngi->_currentScene;

	_book = current->findAniObjectById(ANI_SC37_MINI_BOOK, -1);
	_scene = new PopScene();
	menu_makeBackdrop(_scene, nullptr);
	_scene->addStaticAni(_book, true);
	_book->show1(400, 300, MV_SC37_MINI_BOOK12, 0);

	PictureObject *inactive = current->findPictureObjectById(PIC_SC37_MINI_CLOSE_INACT, 0);

	_scene->addPicture(inactive);
	inactive->setFlags(inactive->_flags | 4);

	PictureObject *active = current->findPictureObjectById(PIC_SC37_MINI_CLOSE_ACT, 0);

	_scene->addPicture(active);
	_closeButton = new UiButton(current, PIC_SC37_MINI_CLOSE_ACT, PIC_SC37_MINI_CLOSE_ACT);
	_closeButton->setEnabled(1);
}

// scene37Mini_dtor (417330)
Scene37Mini::~Scene37Mini() {
	// the lists of the scene hold the objects of SC_37: they are only removed from it
	_scene->_aniObjects.clear();
	_scene->_renderableAnis.clear();

	for (uint i = 0; i < _scene->_pictureObjects.size(); i++)
		_scene->_pictureObjects[i]->setFlags(_scene->_pictureObjects[i]->_flags & 0xFFFB);

	delete _closeButton;
	_closeButton = nullptr;
	_scene->_pictureObjects.clear();
	delete _scene;
	_scene = nullptr;
	_book = nullptr;
}

// scene37Mini_isPageHot (4174A0)
bool Scene37Mini::isPageHot() {
	if (!_book->currMovement() && _scene->findAniObjectAtPos(g_ngi->_mouseVirtX, g_ngi->_mouseVirtY)) {
		const int statics = _book->getStaticsId();

		if (statics == ST_SC37_MINI_BOOK1) {
			if (g_ngi->_mouseVirtX >= 400)
				return true;
		} else if (statics != ST_SC37_MINI_BOOK3 || g_ngi->_mouseVirtX <= 400) {
			return true;
		}
	}

	return false;
}

// scene37Mini_turnPage (417520)
void Scene37Mini::turnPage() {
	if (!isPageHot())
		return;

	const int statics = _book->getStaticsId();

	if (g_ngi->_mouseVirtX <= 400) {
		if (statics == ST_SC37_MINI_BOOK2)
			_book->startMovement(MV_SC37_MINI_BOOK21, 10, -1);
		else if (statics == ST_SC37_MINI_BOOK3)
			_book->startMovement(MV_SC37_MINI_BOOK32, 10, -1);
	} else if (statics == ST_SC37_MINI_BOOK1) {
		_book->startMovement(MV_SC37_MINI_BOOK12, 10, -1);
	} else if (statics == ST_SC37_MINI_BOOK2) {
		_book->startMovement(MV_SC37_MINI_BOOK23, 10, -1);
	}
}

// scene37Mini_close (417660)
void Scene37Mini::close() {
	if (_book->currMovement())
		_book->stopMovement();

	_book->hide();

	BaseModalObject *modal = g_ngi->_modalObject;

	g_ngi->_modalObject = nullptr;
	delete modal;
}

// scene37Mini_handleMessage (4175B0)
bool Scene37Mini::handleMessage(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return false;

	const int message = cmd->_messageNum;

	if (message <= kMsgRButtonDown2004) {
		if (message != kMsgRButtonDown2004) {
			if (message == kMsgLButtonDown) {
				turnPage();
				getGameLoaderInventory()->onMouseLKeyDown(cmd);
				_closeButton->onLeftDown();
				return false;
			}

			if (message == kMsgKeyDown && cmd->_param == 27) {
				close();
				return true;
			}

			return false;
		}

		if (getGameLoaderInventory()->getSelectedItemId() != 0) {
			getGameLoaderInventory()->unselectItem(false);
			return false;
		}
	} else if (message != PIC_SC37_MINI_CLOSE_ACT) {
		return false;
	}

	close();
	return true;
}

// scene37Mini_init (417410)
bool Scene37Mini::init(int counterdiff) {
	_scene->update(g_frameMs);
	getGameLoaderInventory()->getScene()->update(g_frameMs);

	if (isPageHot()) {
		g_ngi->_cursorId = 312;
	} else {
		const int hover = getGameLoaderInventory()->onMouseMove(g_ngi->_mouseScreenPos);

		g_ngi->_cursorId = 311;

		if (hover)
			g_ngi->_cursorId = 312;
	}

	_closeButton->updateHover();
	g_ngi->setCursor(g_ngi->_cursorId);

	if (g_dishCount < 3)
		scene37_updateAlchemyDish();

	return true;
}

// scene37Mini_update (4173E0)
void Scene37Mini::update() {
	_scene->draw();
	getGameLoaderInventory()->render();
	_closeButton->draw();
}

}

// scene37_update (416140): the jump to scene37_flickerLights
void scene37_update() {
	scene37_flickerLights();
}

// scene37_handler (416C50)
int scene37_handler(Command *cmd) {
	if (cmd->_cmd == 20)
		scene37_isTihonGoingToSpot();

	if (cmd->_cmd != kCmdMessage)
		return 0;

	switch (cmd->_messageNum) {
	case MSG_TIHON_OUT:
		g_tihonOut = 1;
		scene37_removeAlchemyItems();
		g_ngi->_gameLoader->_heroId = ANI_ALESHA;
		break;
	case MSG_BAB_HIC:
		scene37_startVarAnim();
		break;
	case MSG_SHOW_MINISCREEN:
		g_ngi->_modalObject = new Scene37Mini();
		break;
	case kMsgUpdate:
		scene37_updateBab();
		scene37_updateTihonPriority();

		if (g_dishCount < 3)
			scene37_updateAlchemyDish();
		break;
	case 109:
		logicVar_set(kVar_Sunduk, 2);
		break;
	default:
		break;
	}

	return 0;
}

// scene37_initScene (416E70)
void scene37_initScene(Scene *sc) {
	g_light1 = sc->findPictureObjectById(PIC_SC37_LIGHT1, 0);
	g_light2 = sc->findPictureObjectById(PIC_SC37_LIGHT2, 0);
	g_light3 = sc->findPictureObjectById(PIC_SC37_LIGHT3, 0);
	g_lightBase1 = 180.0;
	g_lightAmplitude1 = 50.0;
	g_lightBase2 = 60.0;
	g_lightAmplitude2 = 25.0;
	g_lightBase3 = 100.0;
	g_lightAmplitude3 = 50.0;
	g_lightStep = 0.8;
	g_lightPhase = 0.0;
	g_lightJump = 3.0;
	g_lightPeriod = 4;
	g_fire = sc->findAniObjectById(ANI_SC37_FIRE, -1);
	g_fire->startAnimEx(MV_SC37_FIRE, 100, -1, -1);
	g_baba = sc->findAniObjectById(ANI_SC37_BAB, -1);
	g_stupka = sc->findAniObjectById(ANI_SC37_STUPKA, -1);

	Scene *current = g_ngi->_currentScene;

	g_ngi->_currentScene = sc;
	getSc2MctlCompoundBySceneId(sc->_sceneId)->initMctlGraph();
	getSc2MctlCompoundBySceneId(sc->_sceneId)->attachObject(g_tihonAni);
	g_ngi->_currentScene = current;

	g_ngi->_gameLoader->_heroId = ANI_TIHON;
	CursorController_setScene(inputController(g_ngi->_gameLoader.get()), sc->_sceneId);
	g_idleTimer = g_ngi->_updateTicks;
	g_idleReset = 0;
	g_tihonWalking = 0;
	g_tihonOut = 0;

	if (static_cast<uint>(logicVar_get(kVar_Cygan)) > 3 || getGameLoaderInventory()->getCountItemsWithId(ANI_INV_HAT) != 0)
		logicVar_set(kVar_Sunduk, 3);
	else
		logicVar_set(kVar_Sunduk, 1);

	logicVar_set(kVar_BabaYaga, 1);

	if (logicVar_get(kVar_Kotel) != 2 && logicVar_get(kVar_Kotel) != 3)
		logicVar_set(kVar_Kotel, 1);

	g_lastIngredient = 0;
	g_dishCount = 0;
	g_dishMask = 0;
	scene37_syncInventory(sc);

	PictureObject *inactive = sc->findPictureObjectById(PIC_SC37_MINI_CLOSE_INACT, 0);

	inactive->setFlags(inactive->_flags & 0xFFFB);

	PictureObject *active = sc->findPictureObjectById(PIC_SC37_MINI_CLOSE_ACT, 0);

	active->setFlags(active->_flags & 0xFFFB);
}

} // End of namespace Popovich

} // End of namespace NGI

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

#include <math.h>

#include "ngi/ngi.h"
#include "ngi/gameloader.h"
#include "ngi/interaction.h"
#include "ngi/inventory.h"
#include "ngi/messages.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/popovich/popovich.h"
#include "ngi/adv/popovich/framework.h"
#include "ngi/adv/popovich/logicvars.h"
#include "ngi/adv/popovich/sound.h"

namespace NGI {

namespace Popovich {

// the powder keg (scenes 43 to 47): the globals 47F550, 47F554, 47F558 and 47F5C8
int g_kegState; // 47F550: the combine state, the logic var Бочка_сц46
uint16 g_kegSelected; // 47F554: the ingredient taken from the inventory
AniObject *g_kegAni; // 47F558: the keg item of the inventory
int g_kegPlaced; // 47F5C8
AniObject *g_scene46Fitil; // 47F56C: the fuse of the keg in scene 46

namespace {

// ids of gameobj.h
enum {
	ANI_INV_BOCHKA = 5495,
	ANI_INV_BOCHKA_SER = 7406,
	ANI_INV_BOCHKA_SEL = 7410,
	ANI_INV_BOCHKA_SER_SEL = 7422,
	ANI_INV_BOCHKA_FITIL = 5702,
	ANI_INV_BOCHKA_SER_FIT = 7418,
	ANI_INV_BOCHKA_SEL_FIT = 7414,
	ANI_INV_BOCHKA_ALL = 7426,
	ANI_INV_SERA = 5557,
	ANI_INV_SELITRA = 5561,
	ANI_INV_FITIL = 5343,
	MV_AL_TAKE_FITIL = 5488,
	MV_TIH_SPUSK = 5491,
	PIC_CSR_ITN = 312,
	ANI_ALESHA = 317,
	SC_INV = 1065,
	SND_CMN_INV_JOIN = 2519,
	SC_46 = 5293,
	TK_SC43_AL_003 = 7675,
	PIC_SC43_LIGHT1 = 7493,
	PIC_SC43_LIGHT2 = 5468,
	PIC_SC43_LIGHT3 = 5469,
	ANI_SC43_SHADOW = 5484,
	ANI_SC43_SKELETON = 5463,
	ANI_SC43_KOST = 5481,
	ANI_SC43_KULAK = 5476,
	ANI_SC43_SUNDUK = 5471,
	ANI_SC43_STENKA = 5550,
	ANI_TIHON = 400,
	TK_SC43_AL_001 = 7175,
	TK_SC43_AL_004 = 7710,
	TK_SC43_TIH_002 = 7177,
	TK_SC43_TIH_007 = 7711
};
// end ids

// the keg items by state (kKegItems, 470898), the ingredients (470884) and their bits (47088C)
const uint16 kKegItems[8] = {
	ANI_INV_BOCHKA, ANI_INV_BOCHKA_SER, ANI_INV_BOCHKA_SEL, ANI_INV_BOCHKA_SER_SEL,
	ANI_INV_BOCHKA_FITIL, ANI_INV_BOCHKA_SER_FIT, ANI_INV_BOCHKA_SEL_FIT, ANI_INV_BOCHKA_ALL
};
const uint16 kKegIngredients[3] = { ANI_INV_SERA, ANI_INV_SELITRA, ANI_INV_FITIL };
const int kKegBits[3] = { 1, 2, 4 };

PictureObject *g_light1; // 47F478
PictureObject *g_light2; // 47F47C
PictureObject *g_light3; // 47F480
AniObject *g_shadow; // 47F484
double g_flickerCenter; // 47F488
double g_flickerAmplitude; // 47F490
double g_flickerStep; // 47F498
double g_flickerPhase; // 47F4A0
double g_flickerRandom; // 47F4A8
uint g_flickerInterval; // 47F4B0
AniObject *g_skeleton; // 47F4B4
AniObject *g_kost; // 47F4B8
AniObject *g_kulak; // 47F4BC
AniObject *g_sunduk; // 47F4C0
AniObject *g_stenka; // 47F4C4

// rand ()
int randomNumber() {
	return static_cast<int>(g_ngi->_rnd.getRandomNumber(32767));
}

// scene43_flickerLights (418130)
void scene43_flickerLights() {
	const int alpha = static_cast<int>(sin(g_flickerPhase) * g_flickerAmplitude + g_flickerCenter);

	g_flickerPhase = g_flickerStep + g_flickerPhase;

	if (static_cast<uint>(g_ngi->_updateTicks) % g_flickerInterval == 0)
		g_flickerPhase = static_cast<double>(randomNumber()) * g_flickerRandom * 0.00003051850947599719 + g_flickerPhase;

	if (g_flickerPhase > 6.28)
		g_flickerPhase = g_flickerPhase - 6.28;

	g_light1->_picture->setAlpha(alpha);
	g_light2->_picture->setAlpha(alpha);
	g_light3->_picture->setAlpha(alpha);

	if (g_shadow->_flags & 4)
		g_shadow->setAlpha(alpha);
}

// scene43_updatePriorities (418200)
void scene43_updatePriorities() {
	if (g_alesha->getPos().y >= 580) {
		g_skeleton->_z = 10;
		g_kost->_z = 5;
	} else {
		g_skeleton->_z = -2;
		g_kost->_z = -5;
	}

	Movement *movement = g_alesha->currMovement();

	if (movement && movement->_id == MV_AL_TAKE_FITIL) {
		g_kulak->_z = -3;
		g_stenka->_z = -2;
	} else {
		g_kulak->_z = 1;
		g_sunduk->_z = 20;
		g_stenka->_z = 5;
	}

	movement = g_tihonAni->currMovement();

	if (movement && movement->_id == MV_TIH_SPUSK)
		g_tihonAni->_z = 10;
}

} // End of anonymous namespace

// keg_updateCursor (4182E0): the cursor of the scenes 43, 44, 45 and 47
int keg_updateCursor(int *cursor, int objectId, CObject *arg3) {
	if (keg_isReadyToPlace()) {
		*cursor = PIC_CSR_ITN;

		return 1;
	}

	return 0;
}

// keg_aleshaComment (41A170): Alesha says the line when the keg is ready
void keg_aleshaComment(int talkId) {
	if (!g_kegAni)
		return;

	if (logicVar_get(kVar_Bochka_sc46) != 7)
		return;

	if (!(g_alesha->_flags & 4) || (g_alesha->_flags & 0x100))
		return;

	if (!g_alesha->isIdle())
		return;

	Command *cmd = new Command();

	cmd->_param = -1;
	cmd->_cmd = 11;
	cmd->_parentId = ANI_ALESHA;
	cmd->_messageNum = talkId;
	cmd->_wait = 1;
	cmd->_excFlags = 2;
	cmd->postMessage();
}

// keg_loadState (41A230)
void keg_loadState() {
	g_kegState = logicVar_get(kVar_Bochka_sc46);
}

// keg_updateInventory (41A250): the keg item and the ingredient are put together
void keg_updateInventory() {
	Inventory2 *inventory = getGameLoaderInventory();
	int keg = 0;

	for (int i = 0; i < 8; i++) {
		if (static_cast<uint16>(inventory->getCountItemsWithId(kKegItems[i])) == 1)
			keg = kKegItems[i];
	}

	if (keg) {
		bool noIngredient = true;
		const uint16 selected = static_cast<uint16>(inventory->getSelectedItemId());

		for (int i = 0; i < 3; i++) {
			if (kKegIngredients[i] == selected) {
				g_kegSelected = static_cast<uint16>(inventory->getSelectedItemId());
				noIngredient = false;
			}
		}

		Scene *invScene = findScene(SC_INV);

		g_kegAni = nullptr;

		if (keg == selected) {
			g_kegAni = invScene->findAniObjectById(keg, -1);

			if (g_kegAni && g_kegSelected) {
				int state = g_kegState;

				for (int i = 0; i < 3; i++) {
					if (g_kegSelected == kKegIngredients[i])
						state |= kKegBits[i];
				}

				g_kegState = state;
				inventory->removeItem(keg, 1);

				if (g_kegSelected != ANI_INV_FITIL)
					inventory->removeItem(g_kegSelected, 1);

				inventory->addItem(kKegItems[g_kegState], 1);

				PSound *sound = sound_findById(SND_CMN_INV_JOIN);

				if (sound)
					sound->play(0, 0, -1);

				inventory->recalcItemPos();
				logicVar_set(kVar_Bochka_sc46, g_kegState);
				g_kegSelected = 0;
			}
		} else if (noIngredient) {
			g_kegSelected = 0;
		}

		if (g_kegPlaced) {
			inventory->removeItem(keg, 1);
			inventory->addItem(kKegItems[g_kegState], 1);
			inventory->recalcItemPos();
			logicVar_set(kVar_Bochka_sc46, g_kegState);
			g_kegPlaced = 0;
		}
	}

	if (g_ngi->_currentScene->_sceneId == SC_46) {
		if (g_scene46Fitil->currMovement()) {
			g_kegState &= ~4;
			logicVar_set(kS4_VarFitilVBochke, 0);
			g_scene46Fitil->_z = 1;
		}
	}
}

// keg_isReadyToPlace (41A4A0)
bool keg_isReadyToPlace() {
	return g_kegAni && logicVar_get(kVar_Bochka_sc46) == 7;
}

// scene43_handler (418300)
int scene43_handler(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	if (cmd->_messageNum == kMsgLButtonDown) {
		keg_aleshaComment(TK_SC43_AL_003);

		return 0;
	}

	if (cmd->_messageNum != kMsgUpdate)
		return 0;

	if (settings_getDetailLevel() != 1)
		scene43_flickerLights();

	tihon_update(g_tihon);
	scene43_updatePriorities();
	keg_updateInventory();

	if (g_heroAni) {
		const Common::Rect &rc = g_ngi->_sceneRect;
		Scene *scene = g_ngi->_currentScene;

		if (g_heroAni->getPos().x < rc.left + 200)
			scene->_x = -300 - rc.left + g_heroAni->getPos().x;

		if (g_heroAni->getPos().x > rc.right - 200)
			scene->_x = 300 - rc.right + g_heroAni->getPos().x;

		if (g_heroAni->getPos().y < rc.top + 200)
			scene->_y = g_heroAni->getPos().y - rc.top - 300;

		if (g_heroAni->getPos().y > rc.bottom - 200)
			scene->_y = g_heroAni->getPos().y - rc.bottom + 300;
	}

	return 1;
}

// scene43_initScene (418480)
void scene43_initScene(Scene *sc) {
	g_light1 = sc->findPictureObjectById(PIC_SC43_LIGHT1, 0);
	g_light2 = sc->findPictureObjectById(PIC_SC43_LIGHT2, 0);
	g_light3 = sc->findPictureObjectById(PIC_SC43_LIGHT3, 0);
	g_shadow = sc->findAniObjectById(ANI_SC43_SHADOW, -1);
	g_flickerCenter = 180.0;
	g_flickerAmplitude = 50.0;
	g_flickerStep = 0.8;
	g_flickerPhase = 0.0;
	g_flickerRandom = 3.0;
	g_flickerInterval = 4;
	g_skeleton = sc->findAniObjectById(ANI_SC43_SKELETON, -1);
	g_kost = sc->findAniObjectById(ANI_SC43_KOST, -1);
	g_kulak = sc->findAniObjectById(ANI_SC43_KULAK, -1);
	g_sunduk = sc->findAniObjectById(ANI_SC43_SUNDUK, -1);
	g_stenka = sc->findAniObjectById(ANI_SC43_STENKA, -1);

	MctlCompound *compound = getSc2MctlCompoundBySceneId(sc->_sceneId);
	MotionController *motion = MctlCompound_getMotionController(compound, 1);

	tihon_setMotion(g_tihon, motion);
	tihon_setCellGrid(g_tihon, static_cast<MctlGrid *>(MctlCompound_getMotionController(compound, 0)));
	tihon_loadScenePositions(g_tihon, sc->_sceneId);

	Scene *prev = g_ngi->_currentScene;

	g_ngi->_currentScene = sc;
	motion->attachObject(g_tihonAni);
	g_ngi->_currentScene = prev;

	keg_loadState();

	const int flowing = logicVar_getState(kVar_Voda, kS4_StateTechet);

	if (logicVar_get(kVar_Voda) == flowing) {
		music_setTrackEnabled(0, false);
		music_setTrackEnabled(1, true);
	}

	Interact *interaction = getGameLoaderInteractionController()->findInteraction(ANI_TIHON, ANI_ALESHA, 0);

	// guard: the original reads the queue of an interaction that is not there
	MessageQueue *queue = interaction ? interaction->_messageQueue : nullptr;

	if (!queue)
		return;

	// guard: the commands of the queue are read without a test
	Command *first = queue->getCommandByIndex(1);
	Command *second = queue->getCommandByIndex(2);

	if (!first || !second)
		return;

	if (logicVar_get(kVar_Chernaya_peschera) == 1) {
		if (first->_messageNum == TK_SC43_AL_001)
			first->_messageNum = TK_SC43_AL_004;

		if (second->_messageNum == TK_SC43_TIH_002)
			second->_messageNum = TK_SC43_TIH_007;
	} else {
		if (first->_messageNum == TK_SC43_AL_004)
			first->_messageNum = TK_SC43_AL_001;

		if (second->_messageNum == TK_SC43_TIH_007)
			second->_messageNum = TK_SC43_TIH_002;
	}
}

} // End of namespace Popovich

} // End of namespace NGI

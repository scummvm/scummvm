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

#include "ngi/adv/fullpipe/objectnames.h"
#include "ngi/adv/fullpipe/constants.h"

#include "ngi/gameloader.h"
#include "ngi/motion.h"
#include "ngi/adv/fullpipe/scenes.h"
#include "ngi/statics.h"

#include "ngi/interaction.h"
#include "ngi/behavior.h"

#include "math/utils.h"

namespace NGI {

namespace Fullpipe {

struct Swinger {
	AniObject *ani;
	int sfield_4;
	double angle;
	int sx;
	int sy;
	int ix;
	int iy;
	int sflags;
	int sfield_24;
};


void scene18_preload() {
	g_ngi->_scene3 = nullptr;

	for (SceneTagList::iterator s = g_ngi->_gameProject->_sceneTagList->begin(); s != g_ngi->_gameProject->_sceneTagList->end(); ++s) {
		if (s->_sceneId == SC_18) {
			g_ngi->_scene3 = s->_scene;
			s->_scene = nullptr;

			g_ngi->_scene3->findAniObjectByCopy(ANI_WHIRLIGIG_18)->unloadMovements();

			break;
		}
	}
}

void scene18_setupEntrance() {
	GameVar *var = g_ngi->getGameLoaderGameVar()->getSubVarByName("OBJSTATES")->getSubVarByName("SAVEGAME");

	if (var->getSubVarAsInt("Entrance") == TrubaRight)
		var->setSubVarAsInt("Entrance", TrubaLeft);
}

void scene19_setSugarState(Scene *sc) {
	if (g_ngi->getStateId(sO_Sugar) != g_ngi->getStateValue(sO_Sugar, sO_Present)) {
		Scene *oldsc = g_ngi->_currentScene;

		g_ngi->_currentScene = sc;
		sc->findAniObjectByCopy(ANI_CORDIE)->setStatic(ST_CDI_EMPTY2);
		g_ngi->_currentScene = oldsc;
	}
}

void scene19_setMovements(Scene *sc, int entranceId) {
	if (entranceId == TrubaRight) {
		g_vars->scene18_enteredTrubaRight = true;
	} else {
		g_vars->scene18_enteredTrubaRight = false;
		g_vars->scene19_enteredTruba3 = (entranceId == PIC_SC19_RTRUBA3);
	}

	for (uint i = 0; i < g_vars->scene18_swingers.size(); i++) {
		if (!g_vars->scene18_enteredTrubaRight && (g_vars->scene18_swingers[i]->sflags & 0x20)) {
			Scene *oldsc = g_ngi->_currentScene;

			g_vars->scene18_swingers[i]->sflags = 1;

			g_ngi->_currentScene = sc;
			g_vars->scene18_swingers[i]->ani->setStatic(ST_KSL_NORM);
			g_vars->scene18_swingers[i]->ani->_z = 30;
			g_ngi->_currentScene = oldsc;
		}

		sc->removeAni(g_vars->scene18_swingers[i]->ani);
	}

	if (g_vars->scene18_whirlgig->currMovement()) {
		g_vars->scene18_whirlgigMovMum = g_vars->scene18_whirlgig->currMovement()->_curFrame + 1;

		int mx;

		if (g_vars->scene18_whirlgig->currMovement()->_currMovement)
			mx = g_vars->scene18_whirlgig->currMovement()->_currMovement->_phases.size();
		else
			mx = g_vars->scene18_whirlgig->currMovement()->_phases.size();

		if (g_vars->scene18_whirlgigMovMum > mx - 1)
			g_vars->scene18_whirlgigMovMum = -1;
	} else {
		g_vars->scene18_whirlgigMovMum = 0;
	}

	sc->removeAni(g_vars->scene18_boy);
	sc->removeAni(g_vars->scene18_girl);
	sc->stopAllSounds();
}

void scene19_preload() {
	for (SceneTagList::iterator s = g_ngi->_gameProject->_sceneTagList->begin(); s != g_ngi->_gameProject->_sceneTagList->end(); ++s) {
		if (s->_sceneId == SC_18) {
			delete s->_scene;
			s->_scene = g_ngi->_scene3;

			break;
		}
	}
}

void scene18_setupSwingers(AniObject *ani, Scene *sc) {
	Swinger *swinger;

	g_vars->scene18_swingers.clear();

	Scene *oldsc = g_ngi->_currentScene;
	g_ngi->_currentScene = sc;

	for (int i = 0; i < 8; i++) {
		swinger = new Swinger;

		swinger->angle = (double)i * Math::deg2rad<double>(45.0);
		swinger->sx = g_vars->scene18_wheelCenterX - (int)(cos(swinger->angle) * -575.0);
		swinger->sy = g_vars->scene18_wheelCenterY - (int)(sin(swinger->angle) * -575.0) + 87;
		swinger->ix = swinger->sx;
		swinger->iy = swinger->sy;

		if (i) {
			AniObject *newani = new AniObject(ani);

			ani = newani;

			swinger->ani = newani;
			swinger->sflags = 2;

			sc->addStaticAni(newani, 1);
		} else {
			swinger->ani = ani;
			swinger->sflags = g_vars->scene18_girlIsSwinging ? 4 : 1;
		}

		ani->setCurStatics(ani->getStatic(ST_KSL_NORM));
		//ani->setCurMovement(0);
		ani->setPos(swinger->sx, swinger->sy);
		ani->_z = 30;
		ani->_flags |= 4;

		if (swinger->sflags & 2)
			ani->startMovement(MV_KSL_SWINGBOY, 0, -1);
		else if (swinger->sflags & 4)
			ani->startMovement(MV_KSL_SWINGGIRL, 0, -1);
		else
			ani->startMovement(MV_KSL_SWING, 0, -1);

		ani->currMovement()->setCurFrame(g_ngi->_rnd.getRandomNumber(17));

		g_vars->scene18_swingers.push_back(swinger);
	}

	g_ngi->_currentScene = oldsc;
}

void scene18_initScene1(Scene *sc) {
	PicAniInfo info;

	int oldx = g_vars->scene18_wheelCenterX;
	int oldy = g_vars->scene18_wheelCenterY;

	g_vars->scene18_girlIsSwinging = (g_ngi->getStateId(sO_Girl) == g_ngi->getStateValue(sO_Girl, sO_IsSwinging));

	if (sc->_sceneId == SC_18) {
		g_vars->scene18_whirlgig = sc->findAniObjectByCopy(ANI_WHIRLIGIG_18);
		g_vars->scene18_wheelCenterX = 1032;
		g_vars->scene18_wheelCenterY = -318;
	} else {
		g_vars->scene18_whirlgig = sc->findAniObjectByCopy(ANI_WHIRLGIG_19);
		g_vars->scene18_wheelCenterX = 1024;
		g_vars->scene18_wheelCenterY = 242;
	}

	int newx = g_vars->scene18_wheelCenterX - oldx;
	int newy = g_vars->scene18_wheelCenterY - oldy;

	g_vars->scene18_boyJumpX += newx;
	g_vars->scene18_boyJumpY += newy;
	g_vars->scene18_girlJumpX += newx;
	g_vars->scene18_girlJumpY += newy;

	for (uint i = 0; i < g_vars->scene18_swingers.size(); i++) {
		g_vars->scene18_swingers[i]->ani->getPicAniInfo(info);
		sc->addStaticAni(g_vars->scene18_swingers[i]->ani, 1);
		g_vars->scene18_swingers[i]->ani->setPicAniInfo(info);

		g_vars->scene18_swingers[i]->sx += newx;
		g_vars->scene18_swingers[i]->sy += newy;
		g_vars->scene18_swingers[i]->ix += newx;
		g_vars->scene18_swingers[i]->iy += newy;

		Movement *mov = g_vars->scene18_swingers[i]->ani->currMovement();

		if (mov)
			mov->setPos(newx + mov->pivotX(), newy + mov->pivotY());
		else
			g_vars->scene18_swingers[i]->ani->setPos(newx + g_vars->scene18_swingers[i]->ani->pivotX(), newy + g_vars->scene18_swingers[i]->ani->pivotY());
	}

	if (g_vars->scene18_bridgeIsConvoluted && g_vars->scene18_whirlgigMovMum != -1) {
		g_vars->scene18_whirlgig->startMovement(sc->_sceneId != SC_18 ? MV_WHR19_SPIN : MV_WHR18_SPIN, 0, -1);
		g_vars->scene18_whirlgig->currMovement()->setCurFrame(g_vars->scene18_whirlgigMovMum);
	}

	int sndid;

	if (sc->_sceneId == SC_19) {
		if (g_vars->scene18_bridgeIsConvoluted)
			sndid = SND_19_015;
		else
			sndid = SND_19_016;
	} else {
		if (g_vars->scene18_bridgeIsConvoluted)
			sndid = SND_18_006;
		else
			sndid = SND_18_010;
	}

	g_ngi->playSound(sndid, 1);

	g_vars->scene18_boy->getPicAniInfo(info);
	sc->addStaticAni(g_vars->scene18_boy, 1);
	g_vars->scene18_boy->setPicAniInfo(info);

	int x, y;

	if (g_vars->scene18_boy->currMovement()) {
		x = g_vars->scene18_boy->currMovement()->_x;
		y = g_vars->scene18_boy->currMovement()->_y;
	} else {
		x = g_vars->scene18_boy->pivotX();
		y = g_vars->scene18_boy->pivotY();
	}

	g_vars->scene18_boy->setPos(newx + x, newy + y);

	g_vars->scene18_girl->getPicAniInfo(info);
	sc->addStaticAni(g_vars->scene18_girl, 1);
	g_vars->scene18_girl->setPicAniInfo(info);

	if (g_vars->scene18_girl->currMovement()) {
		x = g_vars->scene18_girl->currMovement()->_x;
		y = g_vars->scene18_girl->currMovement()->_y;
	} else {
		x = g_vars->scene18_girl->pivotX();
		y = g_vars->scene18_girl->pivotY();
	}

	g_vars->scene18_girl->setPos(newx + x, newy + y);

	g_vars->scene18_wheelFlipper = false;
	g_vars->scene18_jumpDistance = -1;
	g_vars->scene18_jumpAngle = -1;

	if (g_vars->scene18_enteredTrubaRight) {
		if (sc->_sceneId == SC_19)
			g_ngi->_aniMan2 = nullptr;
		else
			g_ngi->_aniMan2 = g_vars->scene18_swingers[g_vars->scene18_manWheelPosTo]->ani;
	} else {
		g_ngi->_aniMan2 = g_ngi->_aniMan;
	}
}

void scene18_initScene2(Scene *sc) {
	g_vars->scene18_whirlgig = sc->findAniObjectByCopy(ANI_WHIRLIGIG_18);
	g_vars->scene18_wheelCenterX = 1032;
	g_vars->scene18_wheelCenterY = -318;

	AniObject *armchair = sc->findAniObjectByCopy(ANI_KRESLO);

	armchair->loadMovements();

	g_vars->scene18_girlIsSwinging = (g_ngi->getStateId(sO_Girl) == g_ngi->getStateValue(sO_Girl, sO_IsSwinging));

	if (g_ngi->getStateId(sO_Bridge) == g_ngi->getStateValue(sO_Bridge, sO_Convoluted)) {
		g_vars->scene18_bridgeIsConvoluted = true;
		g_ngi->playSound(SND_18_006, 1);
	} else {
		g_vars->scene18_bridgeIsConvoluted = false;
		g_ngi->playSound(SND_18_010, 1);
	}

	scene18_setupSwingers(armchair, sc);

	g_vars->scene18_rotationCounter = 0;
	g_vars->scene18_wheelFlipper = false;
	g_vars->scene18_wheelIsTurning = true;
	g_vars->scene18_kidIsOnWheel = -1;
	g_vars->scene18_boyIsOnWheel = 0;
	g_vars->scene18_girlIsOnWheel = 0;
	g_vars->scene18_boyJumpedOff = true;
	g_vars->scene18_manWheelPosTo = -1;
	g_vars->scene18_jumpDistance = -1;
	g_vars->scene18_jumpAngle = -1;
	g_vars->scene18_manIsReady = false;
	g_vars->scene18_enteredTrubaRight = 0;
	g_vars->scene18_boy = sc->findAniObjectByCopy(ANI_BOY18);
	g_vars->scene18_girl = sc->findAniObjectByCopy(ANI_GIRL18);
	g_vars->scene18_domino = sc->findAniObjectByCopy(ANI_DOMINO_18);
	g_vars->scene18_boyJumpX = 290;
	g_vars->scene18_boyJumpY = -363;
	g_vars->scene18_girlJumpX = 283;
	g_vars->scene18_girlJumpY = -350;

	g_ngi->initArcadeKeys("SC_18");
}

void scene19_initScene2() {
	g_ngi->_aniMan2 = nullptr;
}

int scene18_updateCursor() {
	if (g_vars->scene18_enteredTrubaRight) {
		g_ngi->_cursorId = PIC_CSR_DEFAULT;
	} else {
		g_ngi->updateCursorCommon();

		if (g_ngi->_cursorId == PIC_CSR_ITN) {
			if (g_ngi->_objectIdAtCursor == PIC_SC18_LADDER1) {
				g_ngi->_cursorId = (g_vars->scene18_manY <= 250) ? PIC_CSR_GOD : PIC_CSR_GOU;
			} else if (g_ngi->_objectIdAtCursor == PIC_SC18_LADDER2 || g_ngi->_objectIdAtCursor == PIC_SC18_LADDER3) {
				g_ngi->_cursorId = PIC_CSR_GOU;
			}
		} else if (g_ngi->_cursorId == PIC_CSR_DEFAULT && g_ngi->_objectIdAtCursor == PIC_SC18_DOMIN && g_vars->scene18_domino && (g_vars->scene18_domino->_flags & 4)) {
			g_ngi->_cursorId = PIC_CSR_ITN;
		}
	}

	return g_ngi->_cursorId;
}

int scene19_updateCursor() {
	g_ngi->updateCursorCommon();

	if (g_ngi->_objectIdAtCursor == PIC_SC19_RTRUBA31)
		g_ngi->_cursorId = g_vars->scene19_enteredTruba3 ? PIC_CSR_GOR : PIC_CSR_DEFAULT;

	return g_ngi->_cursorId;
}

void sceneHandler18_clickBoard() {
	if (ABS(967 - g_ngi->_aniMan->pivotX()) > 1 || ABS(379 - g_ngi->_aniMan->pivotY()) > 1 || g_ngi->_aniMan->currStatics()->_id != ST_MAN_RIGHT) {
		MessageQueue *mq = getCurrSceneSc2MotionController()->startMove(g_ngi->_aniMan, 967, 379, 1, ST_MAN_RIGHT);

		if (mq) {
			Command *ex = new Command(0, kCmdMessage, MSG_SC18_MANREADY, 0, 0, 0, 1, 0, 0, 0);

			ex->_excFlags = 2;

			mq->addCommandToEnd(ex);

			postExCommand(g_ngi->_aniMan->_id, 2, 967, 379, 0, -1);
		}
	} else {
		g_vars->scene18_manIsReady = true;
	}
}

void sceneHandler18_showManJumpTo() {
	g_ngi->_aniMan->setStatic(ST_MAN_RIGHT);
	g_ngi->_aniMan->_flags &= 0xFFFB;
	g_ngi->_aniMan->_flags &= 0xFEFF;
	g_vars->scene18_swingers[g_vars->scene18_manWheelPosTo]->sflags = 0x20;

	g_vars->scene18_swingers[g_vars->scene18_manWheelPosTo]->ani->setStatic(ST_KSL_JUMPMAN);
	g_vars->scene18_swingers[g_vars->scene18_manWheelPosTo]->ani->startMovement(MV_KSL_INMAN, 0, -1);
	g_vars->scene18_swingers[g_vars->scene18_manWheelPosTo]->ani->_z = 20;

	g_vars->scene18_manIsReady = false;
	g_vars->scene18_enteredTrubaRight = true;

	g_ngi->_aniMan2 = g_vars->scene18_swingers[g_vars->scene18_manWheelPosTo]->ani;
}

void sceneHandler18and19_showManJump() {
	int x, y;

	if (g_vars->scene18_swingers[g_vars->scene18_manWheelPos]->ani->currMovement()) {
		x = g_vars->scene18_swingers[g_vars->scene18_manWheelPos]->ani->currMovement()->_x;
		y = g_vars->scene18_swingers[g_vars->scene18_manWheelPos]->ani->currMovement()->_y;
	} else {
		x = g_vars->scene18_swingers[g_vars->scene18_manWheelPos]->ani->pivotX();
		y = g_vars->scene18_swingers[g_vars->scene18_manWheelPos]->ani->pivotY();
	}

	g_ngi->_aniMan->show1(x + 62, y + 5, MV_MAN18_JUMPTOTRUBA, 0);
	g_ngi->_aniMan->_z = 35;

	int mqid = 0;

	if (g_vars->scene18_jumpDistance == 1) {
		mqid = QU_SC19_MANJUMP1;
	} else if (g_vars->scene18_jumpDistance == 2) {
		mqid = QU_SC19_MANJUMP2;
	} else if (g_vars->scene18_jumpDistance == 3) {
		mqid = QU_SC19_MANJUMP3;
	}

	if (mqid) {
		MessageQueue *mq = new MessageQueue(g_ngi->_currentScene->findMessageQueue(mqid), 0, 0);

		g_ngi->_aniMan2 = g_ngi->_aniMan;
		g_vars->scene18_enteredTrubaRight = false;

		mq->setFlags(mq->getFlags() | 1);
		mq->run(nullptr);
	}

	g_vars->scene18_swingers[g_vars->scene18_manWheelPos]->sflags = 1;

	g_vars->scene18_swingers[g_vars->scene18_manWheelPos]->ani->setStatic(ST_KSL_NORM);
	g_vars->scene18_swingers[g_vars->scene18_manWheelPos]->ani->_z = 30;
}

void sceneHandler18and19_showGirlJumpTo() {
	g_vars->scene18_girl->stopMovement();
	g_vars->scene18_girl->hide();

	g_vars->scene18_swingers[g_vars->scene18_kidWheelPosTo]->sflags = 4;

	g_vars->scene18_swingers[g_vars->scene18_kidWheelPosTo]->ani->setStatic(ST_KSL_JUMPGIRL);
	g_vars->scene18_swingers[g_vars->scene18_kidWheelPosTo]->ani->startMovement(MV_KSL_INGIRL, 0, -1);

	g_vars->scene18_kidIsOnWheel--;
	g_vars->scene18_girlIsOnWheel--;
}

void sceneHandler18and19_showGirlJump() {
	AniObject *ani = g_vars->scene18_swingers[g_vars->scene18_kidWheelPos]->ani;
	int x, y;

	if (ani->currMovement()) {
		x = ani->currMovement()->_x;
		y = ani->currMovement()->_y;
	} else {
		x = ani->pivotX();
		y = ani->pivotY();
	}

	g_vars->scene18_girl->show1(x - 62, y - 10, MV_GRL18_JUMPFROM, 0);
	g_vars->scene18_girl->_z = 50;
	g_vars->scene18_girl->startMovement(MV_GRL18_JUMPFROM, 0, -1);

	g_vars->scene18_swingers[g_vars->scene18_kidWheelPos]->sflags = 1;

	g_vars->scene18_swingers[g_vars->scene18_kidWheelPos]->ani->setStatic(ST_KSL_REACT);
	g_vars->scene18_swingers[g_vars->scene18_kidWheelPos]->ani->startMovement(MV_KSL_CALMDOWN, 0, -1);

	g_vars->scene18_kidIsOnWheel = 1;
	g_vars->scene18_girlIsOnWheel++;
}

void sceneHandler18and19_showBoyJumpTo() {
	g_vars->scene18_boy->stopMovement();
	g_vars->scene18_boy->hide();

	g_vars->scene18_swingers[g_vars->scene18_kidWheelPosTo]->sflags = 2;
	g_vars->scene18_swingers[g_vars->scene18_kidWheelPosTo]->ani->setStatic(ST_KSL_JUMPBOY);
	g_vars->scene18_swingers[g_vars->scene18_kidWheelPosTo]->ani->startMovement(MV_KSL_INBOY, 0, -1);

	g_vars->scene18_kidIsOnWheel--;
	g_vars->scene18_boyIsOnWheel--;
}

void sceneHandler18and19_showBoyJump() {
	AniObject *ani = g_vars->scene18_swingers[g_vars->scene18_kidWheelPos]->ani;
	int x, y;

	if (ani->currMovement()) {
		x = ani->currMovement()->_x;
		y = ani->currMovement()->_y;
	} else {
		x = ani->pivotX();
		y = ani->pivotY();
	}

	g_vars->scene18_boy->show1(x - 48, y + 8, MV_BOY18_JUMPFROM, 0);
	g_vars->scene18_boy->_z = 50;
	g_vars->scene18_boy->startMovement(MV_BOY18_JUMPFROM, 0, -1);

	g_vars->scene18_swingers[g_vars->scene18_kidWheelPos]->sflags = 1;

	g_vars->scene18_swingers[g_vars->scene18_kidWheelPos]->ani->setStatic(ST_KSL_REACT);
	g_vars->scene18_swingers[g_vars->scene18_kidWheelPos]->ani->startMovement(MV_KSL_CALMDOWN, 0, -1);

	g_vars->scene18_boyJumpedOff = true;
}

void sceneHandler18and19_boyJumpTo() {
	g_vars->scene18_boy->stopMovement();
	g_vars->scene18_boy->show1(g_vars->scene18_boyJumpX, g_vars->scene18_boyJumpY, MV_BOY18_JUMPTO, 0);
	g_vars->scene18_boy->_z = 50;
	g_vars->scene18_boy->startMovement(MV_BOY18_JUMPTO, 0, -1);
}

void sceneHandler18and19_girlJumpTo() {
	g_vars->scene18_girl->stopMovement();
	g_vars->scene18_girl->show1(g_vars->scene18_girlJumpX, g_vars->scene18_girlJumpY, MV_GRL18_JUMPTO, 0);
	g_vars->scene18_girl->_z = 50;
	g_vars->scene18_girl->startMovement(MV_GRL18_JUMPTO, 0, -1);
}

void sceneHandler18and19_manStandArmchair() {
	g_ngi->_aniMan->setStatic(ST_MAN_RIGHT);
	g_ngi->_aniMan->_flags |= 0x100;
	g_ngi->_aniMan->_z = 35;
	g_ngi->_aniMan->startMovement(MV_MAN18_STANDKRESLO, 0, -1);
}

void sceneHandler18and19_drawRiders() {
	g_vars->scene18_rotationCounter++;

	if (g_vars->scene18_rotationCounter >= 359)
		g_vars->scene18_rotationCounter = 0;

	for (uint i = 0; i < g_vars->scene18_swingers.size(); i++) {
		Swinger *swinger = g_vars->scene18_swingers[i];

		double oldangle = swinger->angle;

		swinger->angle += Math::deg2rad<double>(1.0);

		if (swinger->angle > Math::deg2rad<double>(360.0)) {
			swinger->angle -= Math::deg2rad<double>(360.0);
			oldangle -= Math::deg2rad<double>(360.0);
		}

		int ix = g_vars->scene18_wheelCenterX - (int)(cos(swinger->angle) * -575.0);
		int iy = g_vars->scene18_wheelCenterY - (int)(sin(swinger->angle) * -575.0) + 87;

		if (!g_vars->scene18_rotationCounter) {
			ix = swinger->sx;
			iy = swinger->sy;
			swinger->angle = (double)i * Math::deg2rad<double>(45.0);
		}

		if (swinger->ani->currMovement())
			swinger->ani->setPos(ix - swinger->ix + swinger->ani->currMovement()->_x, iy - swinger->iy + swinger->ani->currMovement()->_y);
		else
			swinger->ani->setPos(ix - swinger->ix + swinger->ani->pivotX(), iy - swinger->iy + swinger->ani->pivotY());

		swinger->ix = ix;
		swinger->iy = iy;

		if (!swinger->ani->currMovement()) {
			int mv = 0;

			if (swinger->sflags & 2) {
				mv = MV_KSL_SWINGBOY;
			} else if (swinger->sflags & 4) {
				mv = MV_KSL_SWINGGIRL;
			} else if (swinger->sflags & 0x20) {
				mv = MV_KSL_SWINGMAN;
			} else if (swinger->sflags & 1) {
				mv = MV_KSL_SWING;
			}

			if (mv)
				swinger->ani->startMovement(mv, 0, -1);

			if (swinger->ani->currMovement())
				swinger->ani->currMovement()->_counter = 0;
		}

		if (g_vars->scene18_wheelIsTurning) {
			if ((swinger->sflags & 2) && swinger->angle >= Math::deg2rad<double>(160.0) && oldangle < Math::deg2rad<double>(160.0)) {
				swinger->sflags = 8;
				swinger->ani->setStatic(ST_KSL_BOY);
				swinger->ani->startMovement(MV_KSL_JUMPBOY, 0, -1);
				g_vars->scene18_kidWheelPos = i;
			} else if ((swinger->sflags & 4) && swinger->angle >= Math::deg2rad<double>(162.0) && oldangle < Math::deg2rad<double>(162.0)) {
				swinger->sflags = 16;
				swinger->ani->setStatic(ST_KSL_GIRL);
				swinger->ani->startMovement(MV_KSL_JUMPGIRL, 0, -1);
				g_vars->scene18_kidWheelPos = i;
			} else if (g_vars->scene18_kidIsOnWheel) {
				if (g_vars->scene18_boyIsOnWheel > 0 && (swinger->sflags & 1) && swinger->angle >= Math::deg2rad<double>(185.0) && oldangle < Math::deg2rad<double>(185.0)) {
					g_vars->scene18_kidWheelPosTo = i;
					sceneHandler18and19_boyJumpTo();
				}
			} else if (g_vars->scene18_girlIsOnWheel > 0 && (swinger->sflags & 1) && swinger->angle >= Math::deg2rad<double>(187.0) && oldangle < Math::deg2rad<double>(187.0)) {
				g_vars->scene18_kidWheelPosTo = i;
				sceneHandler18and19_girlJumpTo();
			}

			if (swinger->angle >= Math::deg2rad<double>(200.0) && oldangle < Math::deg2rad<double>(200.0)) {
				if (g_vars->scene18_boyJumpedOff)
					g_vars->scene18_boyIsOnWheel++;

				g_vars->scene18_boyJumpedOff = false;
			}
		}

		if (g_vars->scene18_manIsReady && (swinger->sflags & 1) && swinger->angle >= Math::deg2rad<double>(83.0) && oldangle < Math::deg2rad<double>(83.0)) {
			g_vars->scene18_manWheelPosTo = i;
			sceneHandler18and19_manStandArmchair();
		}

		if (!g_vars->scene18_enteredTrubaRight)
			continue;

		if ((int)i == g_vars->scene18_manWheelPosTo) {
			if (swinger->angle >= Math::deg2rad<double>(170.0) && oldangle < Math::deg2rad<double>(170.0)) {
				g_ngi->_gameLoader->preloadScene(SC_18, TrubaRight);
			} else if (swinger->angle >= Math::deg2rad<double>(25.0) && oldangle < Math::deg2rad<double>(25.0)) {
				g_ngi->_gameLoader->preloadScene(SC_19, TrubaRight);
			} else if (swinger->angle >= Math::deg2rad<double>(240.0) && oldangle < Math::deg2rad<double>(240.0)) {
				g_ngi->_sceneRect.translate(1200, 0);
			}
		}

		if (g_vars->scene18_jumpDistance > 0) {
			if (swinger->sflags & 0x20) {
				double newa = (double)g_vars->scene18_jumpAngle * Math::deg2rad<double>(1.0);

				if (newa <= swinger->angle && oldangle < newa) {
					swinger->ani->setStatic(ST_KSL_MAN);
					swinger->ani->startMovement(MV_KSL_JUMPMAN, 0, -1);
					swinger->ani->_z = 35;

					g_vars->scene18_manWheelPos = i;
				}
			}
		}
	}
}

void sceneHandler18and19_animateRiders() {
	for (uint i = 0; i < g_vars->scene18_swingers.size(); i++) {
		Swinger *swinger = g_vars->scene18_swingers[i];

		if (!swinger->ani->currMovement()) {
			int mv = 0;

			if (swinger->sflags & 2)
				mv = MV_KSL_SWINGBOY;
			else if (swinger->sflags & 4)
				mv = MV_KSL_SWINGGIRL;
			else if (swinger->sflags & 0x20)
				mv = MV_KSL_SWINGMAN;

			if (mv)
				swinger->ani->startMovement(mv, 0, -1);

			if (swinger->ani->currMovement())
				swinger->ani->currMovement()->_counter = 0;
		}
	}
}

int sceneHandler18(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	switch (cmd->_messageNum) {
	case MSG_SC18_CLICKBOARD:
		sceneHandler18_clickBoard();
		break;

	case MSG_SC3_HIDEDOMINO:
		g_vars->scene18_domino->_flags &= 0xFFFB;
		break;

	case MSG_SC18_SHOWMANJUMP:
		sceneHandler18and19_showManJump();
		break;

	case MSG_SC18_MANREADY:
		g_vars->scene18_manIsReady = true;
		break;

	case MSG_SC18_SHOWMANJUMPTO:
		sceneHandler18_showManJumpTo();
		break;

	case MSG_SC18_SHOWGIRLJUMPTO:
		sceneHandler18and19_showGirlJumpTo();
		break;

	case MSG_SC18_SHOWGIRLJUMP:
		sceneHandler18and19_showGirlJump();
		break;

	case MSG_SC18_SHOWBOYJUMPTO:
		sceneHandler18and19_showBoyJumpTo();
		break;

	case MSG_SC18_SHOWBOYJUMP:
		sceneHandler18and19_showBoyJump();
		break;

	case kMsgLButtonDown:
		{
			if (g_vars->scene18_enteredTrubaRight) {
				cmd->_cmd = kCmdNone;
				break;
			}

			AniObject *ani = g_ngi->_currentScene->findAniObjectAtPos(cmd->_sceneClickX, cmd->_sceneClickY);

			if (!ani || !canInteractAny(g_ngi->_aniMan, ani, cmd->_param)) {
				int picId = g_ngi->_currentScene->getPictureObjectIdAtPos(cmd->_sceneClickX, cmd->_sceneClickY);
				PictureObject *pic = g_ngi->_currentScene->findPictureObjectById(picId, 0);

				if (pic && pic->_id == PIC_SC18_DOMIN && g_vars->scene18_domino
					&& (g_vars->scene18_domino->_flags & 4) && g_ngi->_aniMan->isIdle()) {
					if (!(g_ngi->_aniMan->_flags & 0x100) && g_ngi->_msgObjectId2 != g_vars->scene18_domino->_id) {
						handleObjectInteraction(g_ngi->_aniMan, g_vars->scene18_domino, cmd->_param);
						cmd->_cmd = kCmdNone;

						break;
					}
				}

				if (!pic || !canInteractAny(g_ngi->_aniMan, pic, cmd->_param)) {
					if ((g_ngi->_sceneRect.right - cmd->_sceneClickX < 47 && g_ngi->_sceneRect.right < g_ngi->_sceneWidth - 1)
						|| (cmd->_sceneClickX - g_ngi->_sceneRect.left < 47 && g_ngi->_sceneRect.left > 0)) {
						g_ngi->processArcade(cmd);

						g_vars->scene18_manIsReady = false;

						break;
					}
				}
			}
		}
		break;

	case kMsgUpdate:
		if (g_ngi->_aniMan2) {
			int x = g_ngi->_aniMan2->pivotX();

			g_vars->scene18_manY = g_ngi->_aniMan2->pivotY();

			if (x < g_ngi->_sceneRect.left + 200)
				g_ngi->_currentScene->_x = x - 300 - g_ngi->_sceneRect.left;

			if (x > g_ngi->_sceneRect.right - 200)
				g_ngi->_currentScene->_x = x + 300 - g_ngi->_sceneRect.right;

			g_ngi->sceneAutoScrolling();
		}

		if (g_vars->scene18_manIsReady && g_ngi->_aniMan->currMovement())
			g_vars->scene18_manIsReady = false;

		if (g_vars->scene18_bridgeIsConvoluted) {
			if (!g_vars->scene18_wheelFlipper)
				sceneHandler18and19_drawRiders();

			g_vars->scene18_wheelFlipper = !g_vars->scene18_wheelFlipper;

			if (!g_vars->scene18_whirlgig->currMovement()) {
				g_vars->scene18_whirlgig->startMovement(MV_WHR18_SPIN, 0, -1);
				g_ngi->_behaviorManager->update();

				break;
			}
		} else {
			sceneHandler18and19_animateRiders();
		}

		g_ngi->_behaviorManager->update();

		break;

	default:
		break;
	}

	return 0;
}

void sceneHandler19_updateNumRides() {
	int numRides = g_ngi->getStateId(sO_DudeSwinged) + 1;

	if (numRides > 1) {
		g_ngi->setState(sO_Girl, g_ngi->getStateValue(sO_Girl, sO_IsSwinging));

		g_vars->scene18_kidIsOnWheel = 1;
		g_vars->scene18_girlIsOnWheel++;

		numRides = 0;
	}

	g_ngi->setState(sO_DudeSwinged, numRides);
}

int sceneHandler19(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	switch (cmd->_messageNum) {
	case MSG_SC18_SHOWMANJUMP:
		sceneHandler18and19_showManJump();
		break;

	case MSG_SC19_UPDATENUMRIDES:
		sceneHandler19_updateNumRides();
		break;

	case MSG_SC18_SHOWGIRLJUMPTO:
		sceneHandler18and19_showGirlJumpTo();
		break;

	case MSG_SC18_SHOWBOYJUMPTO:
		sceneHandler18and19_showBoyJumpTo();
		break;

	case MSG_SC18_SHOWGIRLJUMP:
		sceneHandler18and19_showGirlJump();
		break;

	case MSG_SC18_SHOWBOYJUMP:
		sceneHandler18and19_showBoyJump();
		break;

	case kMsgLButtonDown:
		if (g_vars->scene18_enteredTrubaRight) {
			switch (g_ngi->_currentScene->getPictureObjectIdAtPos(cmd->_sceneClickX, cmd->_sceneClickY)) {
			case PIC_SC19_RTRUBA1:
				g_vars->scene18_jumpDistance = 1;
				g_vars->scene18_jumpAngle = 331;
				cmd->_cmd = kCmdNone;
				break;

			case PIC_SC19_RTRUBA2:
				g_vars->scene18_jumpDistance = 2;
				g_vars->scene18_jumpAngle = 350;
				cmd->_cmd = kCmdNone;
				break;

			case PIC_SC19_RTRUBA3:
				g_vars->scene18_jumpDistance = 3;
				g_vars->scene18_jumpAngle = 9;
				cmd->_cmd = kCmdNone;
				break;

			default:
				g_vars->scene18_jumpDistance = -1;
				g_vars->scene18_jumpAngle = -1;
				cmd->_cmd = kCmdNone;
				break;
			}
		} else {
			if (g_vars->scene19_enteredTruba3) {
				if (g_ngi->_currentScene->getPictureObjectIdAtPos(cmd->_sceneClickX, cmd->_sceneClickY) == PIC_SC19_RTRUBA3) {
					if (g_ngi->_aniMan->isIdle()) {
						if (!(g_ngi->_aniMan->_flags & 0x100)) {
							PictureObject *pic = g_ngi->_currentScene->findPictureObjectById(PIC_SC19_RTRUBA31, 0);

							handleObjectInteraction(g_ngi->_aniMan, pic, cmd->_param);
							break;
						}
					}
				}
			}
		}
		break;

	case kMsgUpdate:
		if (g_ngi->_aniMan2) {
			int x = g_ngi->_aniMan2->pivotX();

			g_vars->scene18_manY = g_ngi->_aniMan2->pivotY();

			if (x < g_ngi->_sceneRect.left + 200)
				g_ngi->_currentScene->_x = x - 300 - g_ngi->_sceneRect.left;

			if (x > g_ngi->_sceneRect.right - 200)
				g_ngi->_currentScene->_x = x + 300 - g_ngi->_sceneRect.right;
		}

		if (g_vars->scene18_bridgeIsConvoluted) {
			if (!g_vars->scene18_wheelFlipper)
				sceneHandler18and19_drawRiders();

			g_vars->scene18_wheelFlipper = !g_vars->scene18_wheelFlipper;

			if (!g_vars->scene18_whirlgig->currMovement()) {
				g_vars->scene18_whirlgig->startMovement(MV_WHR19_SPIN, 0, -1);

				g_ngi->_behaviorManager->update();

				break;
			}
		} else {
			sceneHandler18and19_animateRiders();
		}

		g_ngi->_behaviorManager->update();

		break;

	default:
		break;
	}

	return 0;
}

} // End of namespace Fullpipe

} // End of namespace NGI

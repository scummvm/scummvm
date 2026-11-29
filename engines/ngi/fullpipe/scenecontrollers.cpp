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
#include "ngi/fullpipe/constants.h"
#include "ngi/fullpipe/scenecontrollers.h"
#include "ngi/fullpipe/sc03controller.h"
#include "ngi/fullpipe/sc04controller.h"
#include "ngi/fullpipe/chaptercontroller.h"
#include "ngi/fullpipe/notebook.h"
#include "ngi/fullpipe/inventorycontroller.h"
#include "ngi/fullpipe/liftcontroller.h"
#include "ngi/fullpipe/tutorialcontroller.h"

namespace NGI {

// CSc01Controller::OnShow: after CFPController::OnShow the margins and offsets of the camera
void Sc01Controller::onShow() {
	FPController::onShow();
	_marginX = 300;
	_marginY = 200;
	_offsetX = 400;
	_offsetY = 300;
}

// CSc02Controller::OnShow: after CFPController::OnShow the margins and offsets of the camera
void Sc02Controller::onShow() {
	FPController::onShow();
	_marginX = 300;
	_marginY = 200;
	_offsetX = 400;
	_offsetY = 300;
}

// CSc05Controller::OnShow: after CFPController::OnShow the margins and offsets of the camera
void Sc05Controller::onShow() {
	FPController::onShow();
	_marginX = 300;
	_marginY = 200;
	_offsetX = 400;
	_offsetY = 300;
}

// CSc06Controller::OnShow: after CFPController::OnShow the margins and offsets of the camera
void Sc06Controller::onShow() {
	FPController::onShow();
	_marginX = 300;
	_marginY = 200;
	_offsetX = 400;
	_offsetY = 300;
}

// CSc07Controller::OnShow: after CFPController::OnShow the margins and offsets of the camera
void Sc07Controller::onShow() {
	FPController::onShow();
	_marginX = 300;
	_marginY = 200;
	_offsetX = 400;
	_offsetY = 300;
}

// CSc08Controller::OnShow: after CFPController::OnShow the margins and offsets of the camera
void Sc08Controller::onShow() {
	FPController::onShow();
	_marginX = 300;
	_marginY = 200;
	_offsetX = 400;
	_offsetY = 300;
}

// CSc09Controller::OnShow: after CFPController::OnShow the margins and offsets of the camera
void Sc09Controller::onShow() {
	FPController::onShow();
	_marginX = 300;
	_marginY = 200;
	_offsetX = 400;
	_offsetY = 300;
}

// CSc10Controller::OnShow: after CFPController::OnShow the margins and offsets of the camera
void Sc10Controller::onShow() {
	FPController::onShow();
	_marginX = 300;
	_marginY = 200;
	_offsetX = 400;
	_offsetY = 300;
}

// CSc11Controller::OnShow: after CFPController::OnShow the margins and offsets of the camera
void Sc11Controller::onShow() {
	FPController::onShow();
	_marginX = 300;
	_marginY = 200;
	_offsetX = 400;
	_offsetY = 300;
}

// CSc12Controller::OnShow: after CFPController::OnShow the margins and offsets of the camera
void Sc12Controller::onShow() {
	FPController::onShow();
	_marginX = 300;
	_marginY = 200;
	_offsetX = 400;
	_offsetY = 300;
}

// CSc13Controller::OnShow: after CFPController::OnShow the margins and offsets of the camera
void Sc13Controller::onShow() {
	FPController::onShow();
	_marginX = 300;
	_marginY = 200;
	_offsetX = 400;
	_offsetY = 300;
}

// CSc15Controller::OnShow: after CFPController::OnShow the margins and offsets of the camera
void Sc15Controller::onShow() {
	FPController::onShow();
	_marginX = 300;
	_marginY = 200;
	_offsetX = 400;
	_offsetY = 300;
}

// CSc16Controller::OnShow: after CFPController::OnShow the margins and offsets of the camera
void Sc16Controller::onShow() {
	FPController::onShow();
	_marginX = 300;
	_marginY = 200;
	_offsetX = 400;
	_offsetY = 300;
}

// CSc17Controller::OnShow: after CFPController::OnShow the margins and offsets of the camera
void Sc17Controller::onShow() {
	FPController::onShow();
	_marginX = 300;
	_marginY = 200;
	_offsetX = 400;
	_offsetY = 300;
}

// CSc18Controller::OnShow: after CFPController::OnShow the margins and offsets of the camera
void Sc18Controller::onShow() {
	FPController::onShow();
	_marginX = 300;
	_marginY = 200;
	_offsetX = 400;
	_offsetY = 300;
}

// CSc19Controller::OnShow: after CSc18Controller::OnShow the margins and offsets of the camera
void Sc19Controller::onShow() {
	Sc18Controller::onShow();
	_follow = nullptr; // +60: set by CSc19Controller::OnShow, the camera does not follow the hero
	_marginX = 300;
	_marginY = 200;
	_offsetX = 400;
	_offsetY = 300;
}

// CSc20Controller::OnShow: after CFPController::OnShow the margins and offsets of the camera
void Sc20Controller::onShow() {
	FPController::onShow();
	_marginX = 300;
	_marginY = 200;
	_offsetX = 400;
	_offsetY = 300;
}

// CSc21Controller::OnShow: after CFPController::OnShow the margins and offsets of the camera
void Sc21Controller::onShow() {
	FPController::onShow();
	_marginX = 300;
	_marginY = 200;
	_offsetX = 400;
	_offsetY = 300;
}

// CSc22Controller::OnShow: after CFPController::OnShow the margins and offsets of the camera
void Sc22Controller::onShow() {
	FPController::onShow();
	_marginX = 300;
	_marginY = 200;
	_offsetX = 400;
	_offsetY = 300;
}

// CSc23Controller::OnShow: after CFPController::OnShow the margins and offsets of the camera
void Sc23Controller::onShow() {
	FPController::onShow();
	_marginX = 300;
	_marginY = 200;
	_offsetX = 400;
	_offsetY = 300;
}

// CSc24Controller::OnShow: after CFPController::OnShow the margins and offsets of the camera
void Sc24Controller::onShow() {
	FPController::onShow();
	_marginX = 300;
	_marginY = 200;
	_offsetX = 400;
	_offsetY = 300;
}

// CSc25Controller::OnShow: after CFPController::OnShow the margins and offsets of the camera
void Sc25Controller::onShow() {
	FPController::onShow();
	_marginX = 300;
	_marginY = 200;
	_offsetX = 400;
	_offsetY = 300;
}

// CSc26Controller::OnShow: after CFPController::OnShow the margins and offsets of the camera
void Sc26Controller::onShow() {
	FPController::onShow();
	_marginX = 300;
	_marginY = 200;
	_offsetX = 400;
	_offsetY = 300;
}

// CSc27Controller::OnShow: after CFPController::OnShow the margins and offsets of the camera
void Sc27Controller::onShow() {
	FPController::onShow();
	_marginX = 300;
	_marginY = 200;
	_offsetX = 400;
	_offsetY = 300;
}

// CSc28Controller::OnShow: after CFPController::OnShow the margins and offsets of the camera
void Sc28Controller::onShow() {
	FPController::onShow();
	_marginX = 300;
	_marginY = 200;
	_offsetX = 400;
	_offsetY = 300;
}

// CSc29Controller::OnShow: after CFPController::OnShow the margins and offsets of the camera
void Sc29Controller::onShow() {
	FPController::onShow();
	_marginX = 300;
	_marginY = 200;
	_offsetX = 400;
	_offsetY = 300;
}

// CSc30Controller::OnShow: after CFPController::OnShow the margins and offsets of the camera
void Sc30Controller::onShow() {
	FPController::onShow();
	_marginX = 300;
	_marginY = 200;
	_offsetX = 400;
	_offsetY = 300;
}

// CSc31Controller::OnShow: after CFPController::OnShow the margins and offsets of the camera
void Sc31Controller::onShow() {
	FPController::onShow();
	_marginX = 300;
	_marginY = 200;
	_offsetX = 400;
	_offsetY = 300;
}

// CSc32Controller::OnShow: after CFPController::OnShow the margins and offsets of the camera
void Sc32Controller::onShow() {
	FPController::onShow();
	_marginX = 300;
	_marginY = 200;
	_offsetX = 400;
	_offsetY = 300;
}

// CSc33Controller::OnShow: after CFPController::OnShow the margins and offsets of the camera
void Sc33Controller::onShow() {
	FPController::onShow();
	_marginX = 300;
	_marginY = 200;
	_offsetX = 400;
	_offsetY = 300;
}

// CSc34Controller::OnShow: after CFPController::OnShow the margins and offsets of the camera
void Sc34Controller::onShow() {
	FPController::onShow();
	_marginX = 300;
	_marginY = 200;
	_offsetX = 400;
	_offsetY = 300;
}

// CSc35Controller::OnShow: after CFPController::OnShow the margins and offsets of the camera
void Sc35Controller::onShow() {
	FPController::onShow();
	_marginX = 300;
	_marginY = 200;
	_offsetX = 400;
	_offsetY = 300;
}

// CSc36Controller::OnShow: after CFPController::OnShow the margins and offsets of the camera
void Sc36Controller::onShow() {
	FPController::onShow();
	_marginX = 300;
	_marginY = 200;
	_offsetX = 400;
	_offsetY = 300;
}

// CSc37Controller::OnShow: after CFPController::OnShow the margins and offsets of the camera
void Sc37Controller::onShow() {
	FPController::onShow();
	_marginX = 300;
	_marginY = 200;
	_offsetX = 400;
	_offsetY = 300;
}

// CSc38Controller::OnShow: after CFPController::OnShow the margins and offsets of the camera
void Sc38Controller::onShow() {
	FPController::onShow();
	_marginX = 300;
	_marginY = 200;
	_offsetX = 400;
	_offsetY = 300;
}

// CSplashScreenController::CreateControllers: the class of the scene number, else CFPController
void createSceneController(int sceneId) {
	switch (sceneId) {
	case SC_1:
		new Sc01Controller(sceneId);
		break;
	case SC_2:
		new Sc02Controller(sceneId);
		break;
	case SC_3:
		new Sc03Controller(sceneId);
		break;
	case SC_4:
		new Sc04Controller(sceneId);
		break;
	case SC_5:
		new Sc05Controller(sceneId);
		break;
	case SC_6:
		new Sc06Controller(sceneId);
		break;
	case SC_7:
		new Sc07Controller(sceneId);
		break;
	case SC_8:
		new Sc08Controller(sceneId);
		break;
	case SC_9:
		new Sc09Controller(sceneId);
		break;
	case SC_10:
		new Sc10Controller(sceneId);
		break;
	case SC_11:
		new Sc11Controller(sceneId);
		break;
	case SC_12:
		new Sc12Controller(sceneId);
		break;
	case SC_13:
		new Sc13Controller(sceneId);
		break;
	case SC_15:
		new Sc15Controller(sceneId);
		break;
	case SC_16:
		new Sc16Controller(sceneId);
		break;
	case SC_17:
		new Sc17Controller(sceneId);
		break;
	case SC_18:
		new Sc18Controller(sceneId);
		break;
	case SC_19:
		new Sc19Controller(sceneId);
		break;
	case SC_20:
		new Sc20Controller(sceneId);
		break;
	case SC_21:
		new Sc21Controller(sceneId);
		break;
	case SC_22:
		new Sc22Controller(sceneId);
		break;
	case SC_23:
		new Sc23Controller(sceneId);
		break;
	case SC_24:
		new Sc24Controller(sceneId);
		break;
	case SC_25:
		new Sc25Controller(sceneId);
		break;
	case SC_26:
		new Sc26Controller(sceneId);
		break;
	case SC_27:
		new Sc27Controller(sceneId);
		break;
	case SC_28:
		new Sc28Controller(sceneId);
		break;
	case SC_29:
		new Sc29Controller(sceneId);
		break;
	case SC_30:
		new Sc30Controller(sceneId);
		break;
	case SC_31:
		new Sc31Controller(sceneId);
		break;
	case SC_32:
		new Sc32Controller(sceneId);
		break;
	case SC_33:
		new Sc33Controller(sceneId);
		break;
	case SC_34:
		new Sc34Controller(sceneId);
		break;
	case SC_35:
		new Sc35Controller(sceneId);
		break;
	case SC_36:
		new Sc36Controller(sceneId);
		break;
	case SC_37:
		new Sc37Controller(sceneId);
		break;
	case SC_38:
		new Sc38Controller(sceneId);
		break;
	case SC_CHAPTER:
		new ChapterController(sceneId);
		break;
	case SC_NOTEBOOK:
		new Notebook(sceneId);
		break;
	case SC_LIFT:
		new LiftController(sceneId);
		break;
	case SC_TUTORIAL:
		new TutorialController(sceneId);
		break;
	case 0: // the inventory scene (CGame +116)
		new InventoryController(sceneId);
		break;
	default:
		new FPController(sceneId);
		break;
	}
}

} // End of namespace NGI

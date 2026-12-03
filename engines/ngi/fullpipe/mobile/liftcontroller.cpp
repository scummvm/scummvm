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

#include "common/debug.h"

#include "ngi/ngi.h"
#include "ngi/input.h"
#include "ngi/fullpipe/constants.h"
#include "ngi/fullpipe/mobile/hintmanager.h"
#include "ngi/fullpipe/lift.h"
#include "ngi/fullpipe/mobile/liftcontroller.h"
#include "ngi/fullpipe/mobile/tutorialmanager.h"
#include "ngi/scene.h"
#include "ngi/statics.h"

namespace NGI {

namespace {

enum {
	kPicLiftBackground = 23038, // PIC_LIFT_BGR (0x59FE)
	kAniLiftButtonBig = 23039, // ANI_LIFTBUTTON_BIG (0x59FF)
	kBigStatics = 23040, // CLiftController::GetStaticsNormal(big)
	kSceneStatics = 23070
};

} // End of anonymous namespace

// CLiftController::CLiftController
LiftController::LiftController(int sceneId) : FPController(sceneId) {
}

// CLiftController::GetStaticsNormal
int LiftController::getStaticsNormal(int staticsId, bool big) const {
	const int base = big ? kBigStatics : kSceneStatics;
	return 3 * ((staticsId - base) / 3) + base;
}

// CLiftController::IsStaticsNormal
bool LiftController::isStaticsNormal(int staticsId, bool big) const {
	const int base = big ? kBigStatics : kSceneStatics;
	return (staticsId - base) % 3 == 0;
}

// CLiftController::CountStaticNormal: the big buttons that are enabled
int LiftController::countStaticNormal() const {
	int count = 0;
	for (const Button &button : _buttons)
		count += isStaticsNormal(button.big->_statics->_staticsId, true);
	return count;
}

// CLiftController::SortButtons: a big ANI_LIFTBUTTON_BIG copy for every button, two in a row
void LiftController::sortButtons(const Common::Array<AniObject *> &buttons) {
	_selected = nullptr;
	_time = 0;
	PictureObject *background = _scene->findPictureObjectById(kPicLiftBackground, 0);
	AniObject *original = _scene->findAniObjectById(kAniLiftButtonBig, 0);
	if (!background || !original) {
		warning("The scene of the lift view lacks its background or the big button");
		return;
	}

	for (uint i = 0; i < buttons.size(); ++i) {
		AniObject *big = new AniObject(original);
		big->assignCopyId(&_scene->_aniObjects); // CScene::AddAni(big, 0): copy number
		_scene->addAni(big, true);
		big->_flags |= 4; // CVisibleObject +8 |= 1: visible
		const float x = background->_x + 52.0f + (i & 1) * 65.0f;
		const float y = background->_y + 64.0f + (i >> 1) * 85.0f;
		big->setCenter(Common::Point(x, y));
		big->setStatic(buttons[i]->_statics->_staticsId - 30);
		if (i + 1 == buttons.size() && buttons[i]->pivotX() > buttons[0]->pivotX())
			big->setCenter(Common::Point(background->_x + 52 + 65, y));

		Button button;
		button.big = big;
		button.small = buttons[i];
		_buttons.push_back(button);
	}

	// lift tutorials: scene 3 with one pressable button, scene 38 with two or fewer; the scene's
	// tutorial (ADDITIONAL_TUTORIAL_LIFT, _1) is activated and EXTRA_TUTORIAL_SEE_LIFT finished
	const int sceneId = g_ngi->getSceneInStack(0)->_sceneId;
	if (sceneId == SC_3) {
		if (countStaticNormal() != 1)
			return;
		g_ngi->_tutorialManager->activateTutorial("ADDITIONAL_TUTORIAL_LIFT");
		g_ngi->_tutorialManager->findTutorial("EXTRA_TUTORIAL_SEE_LIFT")->setState(4);
	} else if (g_ngi->getSceneInStack(0)->_sceneId == SC_38) {
		if (countStaticNormal() <= 2) {
			g_ngi->_tutorialManager->activateTutorial("ADDITIONAL_TUTORIAL_LIFT_1");
			g_ngi->_tutorialManager->findTutorial("EXTRA_TUTORIAL_SEE_LIFT")->setState(4);
		}
	}
}

// CLiftController::OnHide: RemoveCopies, clears the map, hides the scene 3 hint
// (CHintManager::HideHint); CInventory::SetItemsState(0) is not ported
void LiftController::onHide() {
	_scene->removeCopies();
	_buttons.clear();
	_selected = nullptr;
	_time = 0;
	if (g_ngi->getSceneInStack(0)->_sceneId == SC_3)
		g_ngi->_hintManager->hideHint(g_ngi->getSceneInStack(0));
}

// CLiftController::OnUpdate: the scene below goes on (CScene::Update); 100 ms after a button
// was lit it is pressed in the scene and the view closes
void LiftController::onUpdate(uint32 elapsed) {
	g_ngi->getSceneInStack(0)->update(elapsed);
	if (!_selected)
		return;
	_time += elapsed;
	if (_time > 100) {
		for (const Button &button : _buttons) {
			if (button.big == _selected) {
				g_ngi->lift().onButtonUpBig(button.small);
				break;
			}
		}
		g_ngi->popScene();
	}
}

// CLiftController::OnMouseLKeyUp: an enabled big button is lit, a tap anywhere else closes the view
bool LiftController::onMouseLKeyUp(uint32 id, float x, float y) {
	GameObject *object = g_ngi->_inputController->getInteractHitObject();
	AniObject *hit = object && object->_id == kAniLiftButtonBig ? static_cast<AniObject *>(object) : nullptr;
	if (hit && hit->_statics && isStaticsNormal(hit->_statics->_staticsId, true)) {
		_selected = hit;
		g_ngi->playSound(SND_CMN_032, 0); // CSoundManager::Play(0xDBD)
		_selected->setStatic(getStaticsHilite(_selected->_statics->_staticsId, true));
	} else {
		g_ngi->popScene();
	}
	return true;
}

// CLiftController::GetCursorType: the hand over an enabled big button. Cursors of pushed scenes
// are not driven by controllers yet (D11); the cursor 4 list check is not ported
int LiftController::getCursorType(float x, float y) {
	GameObject *object = g_ngi->_inputController->getInteractHitObject();
	AniObject *hit = object && object->_id == kAniLiftButtonBig ? static_cast<AniObject *>(object) : nullptr;
	return hit && hit->_statics && isStaticsNormal(hit->_statics->_staticsId, true);
}

} // End of namespace NGI

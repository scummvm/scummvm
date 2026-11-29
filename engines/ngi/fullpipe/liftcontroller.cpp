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
#include "ngi/fullpipe/constants.h"
#include "ngi/fullpipe/lift.h"
#include "ngi/fullpipe/liftcontroller.h"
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

void warnOnce(const char *what) {
	static Common::HashMap<Common::String, bool> reported;
	if (!reported.contains(what)) {
		reported[what] = true;
		warning("STUB/untested: %s", what);
	}
}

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
		_scene->addAni(big, true);
		big->_flags |= 4; // CVisibleObject +8 |= 1: visible
		const float x = background->_x + 52.0f + (i & 1) * 65.0f;
		const float y = background->_y + 64.0f + (i >> 1) * 85.0f;
		// ADAPTATION: the center depends on the size of the statics here, so the statics comes first (the original sets the center first)
		big->_statics = big->getStatic(buttons[i]->_statics->_staticsId - 30);
		big->setCenter(Common::Point(x, y));
		if (i + 1 == buttons.size() && buttons[i]->_x > buttons[0]->_x)
			big->setCenter(Common::Point(background->_x + 52 + 65, y));

		Button button;
		button.big = big;
		button.small = buttons[i];
		_buttons.push_back(button);
	}

	// the tutorials of the lift (CTutorialManager::ActivateTutorial ADDITIONAL_TUTORIAL_LIFT in the scenes 3 and 38) are not ported
	const int sceneId = g_ngi->getSceneInStack(0)->_sceneId;
	if ((sceneId == SC_3 && countStaticNormal() == 1) || (sceneId == SC_38 && countStaticNormal() <= 2))
		warnOnce("CLiftController::SortButtons: the additional lift tutorials are not ported");
}

// CLiftController::OnHide: the big buttons go away. ADAPTATION: CScene::RemoveCopies removes every copy of the scene, these are the ones that
// SortButtons made. CInventory::SetItemsState(0) and the hint of the scene 3 (CHintManager::HideHint) are not ported.
void LiftController::onHide() {
	for (const Button &button : _buttons) {
		_scene->removeAni(button.big);
		delete button.big;
	}
	_buttons.clear();
	_selected = nullptr;
	_time = 0;
	if (g_ngi->getSceneInStack(0)->_sceneId == SC_3)
		warnOnce("CHintManager::HideHint (the scene 3 hint) is not ported");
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
	AniObject *hit = _scene->findAniObjectAtPos(x, y);
	if (hit && hit->_id == kAniLiftButtonBig && hit->_statics && isStaticsNormal(hit->_statics->_staticsId, true)) {
		_selected = hit;
		g_ngi->playSound(SND_CMN_032, 0); // CSoundManager::Play(0xDBD)
		_selected->_statics = _selected->getStatic(getStaticsHilite(_selected->_statics->_staticsId, true));
	} else {
		g_ngi->popScene();
	}
	return true;
}

// CLiftController::GetCursorType: the hand over an enabled big button. Cursors of pushed scenes
// are not driven by controllers yet (D11); the cursor 4 list check is not ported
int LiftController::getCursorType(float x, float y) {
	AniObject *hit = _scene->findAniObjectAtPos(x, y);
	return hit && hit->_id == kAniLiftButtonBig && hit->_statics && isStaticsNormal(hit->_statics->_staticsId, true);
}

} // End of namespace NGI

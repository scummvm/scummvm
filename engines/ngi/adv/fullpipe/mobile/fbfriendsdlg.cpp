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

#include "common/array.h"

#include "ngi/ngi.h"
#include "ngi/guimanager.h"
#include "ngi/input.h"
#include "ngi/scene.h"
#include "ngi/sceneobjects.h"
#include "ngi/adv/fullpipe/constants.h"
#include "ngi/adv/fullpipe/mobile/controllerhelpers.h"
#include "ngi/adv/fullpipe/mobile/fbfriendsdlg.h"
#include "ngi/adv/fullpipe/mobile/friend.h"
#include "ngi/adv/fullpipe/mobile/platformservices.h"

namespace NGI {

namespace Fullpipe {

bool FBFriendsDlgController::_confirmUnlock = false;
int FBFriendsDlgController::_timerShowingFriends = -1;

// CFB_Friends_DlgController::m_friends (2ED268)
static Common::Array<Friend *> &shownFriends() {
	static Common::Array<Friend *> friends;
	return friends;
}

// the three friend icons of the scene (PIC_FB_ICON1 .. 3) are shown or hidden together
static void showIcons(Scene *scene, bool show) {
	for (int id = PIC_FB_ICON1; id <= PIC_FB_ICON3; id++) {
		PictureObject *icon = scene->findPictureObjectById(id, 0);
		if (!icon)
			continue;
		// CVisibleObject +8 bit 0 is bit 4 of _flags here (D62)
		if (show)
			icon->_flags |= 4;
		else
			icon->_flags &= ~4;
	}
}

// CFB_Friends_DlgController::CFB_Friends_DlgController (197C88)
FBFriendsDlgController::FBFriendsDlgController(int sceneId) : FPGuiController(sceneId) {
}

// CFB_Friends_DlgController::~CFB_Friends_DlgController (197CC8)
FBFriendsDlgController::~FBFriendsDlgController() {
	clear();
}

// CFB_Friends_DlgController::Clear (197CB0)
void FBFriendsDlgController::clear() {
	shownFriends().clear();
}

// CFB_Friends_DlgController::UpdateFriends (197FE0): only the test mode fills the list (D1600)
void FBFriendsDlgController::updateFriends() {
	clear();
	const Common::Array<Friend *> &friends = settingsFriends();
	if (!_confirmUnlock) {
		for (uint i = 0; i < friends.size(); i++) {
			if (friends[i]->getUnlockedChapter() == -1)
				friends[i]->setShowing(true);
		}
	}

	for (uint i = 0; i < friends.size(); i++) {
		_timerShowingFriends = 0;
		if (friends[i]->isShowing()) {
			if (shownFriends().size() >= 3)
				return;
			Friend *person = friends[i];
			// PP_ogl::PP_CreateTextureFromUrl of the url of the friend: no download here, no texture
			platformQuery("PP_CreateTextureFromUrl");
			person->createTexture(0, 66, 66);
			person->setShowing(false);
			shownFriends().push_back(person);
		}
	}
}

// CFB_Friends_DlgController::OnUpdate (197E38)
void FBFriendsDlgController::onUpdate(uint32 elapsed) {
	if (_timerShowingFriends == -1 || !_confirmUnlock)
		return;

	_timerShowingFriends += elapsed;
	if (_timerShowingFriends <= 1999)
		return;

	_timerShowingFriends = -1;
	_confirmUnlock = false;
	if (Scene *scene = g_ngi->findScene(SC_FB_FRIENDS)) {
		showIcons(scene, false);
		if (GuiElement *text = sceneGuiElement(scene, "TEXT_FB_INVITE")) {
			text->setPos(215.0f, 310.0f);
			static_cast<GuiText *>(text)->setText("STR_FB_CONFIRM_INVITE");
		}
	}
	_confirmShown = true;
}

// CFB_Friends_DlgController::OnShow (1980DC)
void FBFriendsDlgController::onShow() {
	_confirmShown = false;
	Scene *scene = g_ngi->findScene(SC_FB_FRIENDS);
	if (!scene)
		return;

	showIcons(scene, true);
	if (GuiElement *text = sceneGuiElement(scene, "TEXT_FB_INVITE")) {
		text->setPos(215.0f, 325.0f);
		static_cast<GuiText *>(text)->setText("STR_FB_INVITE");
	}

	GuiElement *invite = sceneGuiElement(scene, "BTN_FRIENDS_INVITE");
	if (_confirmUnlock) {
		if (invite)
			invite->hideAndDeactivate();
		_timerShowingFriends = 0;
	} else {
		if (invite)
			invite->showAndActivate();
		updateFriends();
	}
}

// CFB_Friends_DlgController::OnHide (197D06)
void FBFriendsDlgController::onHide() {
	clear();
}

// CFB_Friends_DlgController::OnRender (197B58)
void FBFriendsDlgController::onRender(Common::Point scroll) {
	const Common::Array<Friend *> &friends = shownFriends();
	for (uint i = 0; i < friends.size(); i++) {
		if (i <= 2 && !_confirmShown)
			friends[i]->render(static_cast<float>(83 * i + 298), 223.0f, 0.0f);
	}
}

// CFB_Friends_DlgController::OnRenderTop (197B4C): empty
void FBFriendsDlgController::onRenderTop(Common::Point scroll) {
}

// CFB_Friends_DlgController::OnRenderBottom (197D90): a dim quad of 0.4
void FBFriendsDlgController::onRenderBottom(Common::Point scroll) {
	dimScreen(0.4f);
}

// CFB_Friends_DlgController::OnGuiEvent (197D10)
void FBFriendsDlgController::onGuiEvent(const Common::String &id, const Common::String &event) {
	if (event != "unpress")
		return;

	if (id != "BTN_FRIENDS_CLOSE") {
		if (id == "BTN_FRIENDS_INVITE")
			showNotImplemented("Facebook invite (PP_FB_SendInvite)");
	} else if (!_confirmUnlock) {
		g_ngi->popScene();
		if (_confirmShown)
			g_ngi->popScene();
	}
}

// CFB_Friends_DlgController::OnMouseLKeyDown (197B52): the click stays in the dialog
bool FBFriendsDlgController::onMouseLKeyDown(uint32 id, float x, float y) {
	return true;
}

// CFB_Friends_DlgController::OnMouseLKeyUp (197BBC): an empty icon slot invites a friend
bool FBFriendsDlgController::onMouseLKeyUp(uint32 id, float x, float y) {
	if (_confirmUnlock)
		return false;

	const VisibleObject *hit = g_ngi->_inputController->getHitObject();
	if (!hit)
		return true;

	// the original compares the bytes of the vector: 4 per friend
	const uint count = shownFriends().size();
	bool invite = false;
	if (hit->_id == PIC_FB_ICON1)
		invite = count == 0;
	else if (hit->_id == PIC_FB_ICON2)
		invite = count <= 1;
	else if (hit->_id == PIC_FB_ICON3)
		invite = count <= 2;

	if (invite)
		showNotImplemented("Facebook invite (PP_FB_SendInvite)");
	return true;
}

} // End of namespace Fullpipe

} // End of namespace NGI

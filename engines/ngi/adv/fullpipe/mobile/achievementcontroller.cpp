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
#include "ngi/font.h"
#include "ngi/gameloader.h"
#include "ngi/gfx.h"
#include "ngi/guimanager.h"
#include "ngi/scene.h"
#include "ngi/adv/fullpipe/constants.h"
#include "ngi/adv/fullpipe/mobile/achievementcontroller.h"
#include "ngi/adv/fullpipe/mobile/achievements.h"
#include "ngi/adv/fullpipe/mobile/controllerhelpers.h"

namespace NGI {

namespace Fullpipe {

// CAchievementController::CAchievementController (196E3C)
AchievementController::AchievementController(int sceneId) : FPGuiController(sceneId) {
	_nameFont = g_ngi->getFont("impact_24.fnt");
	_descriptionFont = g_ngi->getFont("impact_24_grey.fnt");
}

// CAchievementController::SetAchievement (196AA0)
void AchievementController::setAchievement(Achievement *achievement) {
	_achievement = achievement;
	if (achievement->_state == Achievement::kReached)
		_icon = achievement->_icon;
	else
		_icon = g_ngi->findScene(SC_COMMON)->findPictureObjectById(PIC_ACHIEVEMENT_0, 0);
	_name = achievement->_name;
	if (_achievement && _achievement->_state == Achievement::kNotReached)
		_description = achievement->_descriptionNoReach;
	else
		_description = achievement->_description;
}

// CAchievementController::OnShow (1976D8)
void AchievementController::onShow() {
	FPGuiController::onShow();
	_fbIcon = _scene->findPictureObjectById(PIC_SC_ACHIEVEMENT_FB_ICON, 0);
	GuiManager *gui = _scene->_guiManager.get();
	if (g_ngi->_gameVersion >= 202104 || (_achievement && (_achievement->_state == Achievement::kNotReached || _achievement->_isFB))) {
		gui->getElement("BTN_SC_ACHIEVEMENT_CLOSE")->setPos(345, 374);
		gui->getElement("BTN_SC_ACHIEVEMENT_FB")->hideAndDeactivate();
	} else {
		gui->getElement("BTN_SC_ACHIEVEMENT_CLOSE")->setPos(430, 374);
		gui->getElement("BTN_SC_ACHIEVEMENT_FB")->showAndActivate();
	}
}

// CAchievementController::OnHide (1967F4)
void AchievementController::onHide() {
	_icon = nullptr;
	_achievement = nullptr;
	_description.clear();
}

// CAchievementController::OnRender (19680C)
void AchievementController::onRender(Common::Point scroll) {
	if (_icon)
		_icon->renderAtPos(230, 145, true);
	_nameFont->print(g_ngi->_backgroundSurface, _name, 360.0f, 194.0f, 224.0f, 68.0f, BitmapFont::kAlignLeft, BitmapFont::kVerticalCenter);
	_descriptionFont->print(g_ngi->_backgroundSurface, _description, 235.0f, 282.0f, 360.0f, 80.0f, BitmapFont::kAlignCenter, BitmapFont::kVerticalCenter);
	if (_achievement && _achievement->_isFB)
		_fbIcon->render(scroll);
}

// CAchievementController::OnRenderBottom (196FF8): black quad of opacity 0.4 over the screen
void AchievementController::onRenderBottom(Common::Point scroll) {
	dimScreen(0.4f);
}

// CAchievementController::OnMouseLKeyUp (1967EC)
bool AchievementController::onMouseLKeyUp(uint32 id, float x, float y) {
	return true;
}

// CAchievementController::OnGuiEvent (196F90)
void AchievementController::onGuiEvent(const Common::String &id, const Common::String &event) {
	if (event != "unpress")
		return;
	if (id == "BTN_SC_ACHIEVEMENT_FB") {
		if (_achievement->_state != Achievement::kReached)
			return;
		_achievement->fbPublish(0, 0, nullptr);
		g_ngi->popScene();
	} else if (id == "BTN_SC_ACHIEVEMENT_CLOSE" || id == "BTN_SC_ACHIEVEMENT_CLOSE_1") {
		g_ngi->popScene();
	}
}

} // End of namespace Fullpipe

} // End of namespace NGI

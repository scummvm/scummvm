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
#include "ngi/gfx.h"
#include "ngi/guimanager.h"
#include "ngi/scene.h"
#include "ngi/fullpipe/mobile/achievements.h"
#include "ngi/fullpipe/mobile/achievementscontroller.h"
#include "ngi/fullpipe/mobile/achievementspage.h"

namespace NGI {

// CAchievementsController::CAchievementsController (196B30)
AchievementsController::AchievementsController(int sceneId) : FPGuiController(sceneId) {
}

// CAchievementsController::~CAchievementsController (196BC8)
AchievementsController::~AchievementsController() {
	cleanPages();
}

// CAchievementsController::IsAchievementVisible (196B64)
bool AchievementsController::isAchievementVisible(const Achievement *achievement, bool reachedOnly) const {
	if ((reachedOnly && achievement->_state != Achievement::kReached)
			|| (achievement->getParentAchievement() && achievement->_state == Achievement::kNotReached))
		return false;
	return !achievement->isAnyChildReached();
}

// CAchievementsController::CleanPages (196B96)
void AchievementsController::cleanPages() {
	for (uint i = 0; i < _pages.size(); i++) {
		_pages[i]->onHide();
		delete _pages[i];
	}
	_pages.clear();
}

// CAchievementsController::RepopulatePages (1973E0)
void AchievementsController::repopulatePages(bool reachedOnly) {
	cleanPages();
	const Common::Array<Achievement *> &achievements = g_ngi->_achievementsManager->_achievements;
	int last = -1;
	if (reachedOnly) {
		last = static_cast<int>(achievements.size()) - 1;
	} else {
		for (uint i = 0; i < achievements.size(); i++) {
			if (achievements[i]->_state == Achievement::kReached)
				last = i;
		}
	}
	if (last != -1) {
		for (int i = 0; i <= last; i++) {
			Achievement *achievement = achievements[i];
			if (!isAchievementVisible(achievement, reachedOnly))
				continue;
			AchievementsPage *page;
			if (!_pages.empty() && _pages.back()->size() <= 319) {
				page = _pages.back();
			} else {
				page = new AchievementsPage(_scene);
				_pages.push_back(page);
			}
			page->addAchievement(achievement);
		}
	}
	if (static_cast<uint>(_curPage) >= _pages.size())
		_curPage = static_cast<int>(_pages.size()) - 1;
	for (uint i = 0; i < _pages.size(); i++)
		_pages[i]->onShow();
	checkButtons();
}

// CAchievementsController::CheckButtons (1970A0)
void AchievementsController::checkButtons() {
	GuiManager *gui = _scene->_guiManager.get();
	if (_curPage > 0)
		gui->getElement("BTN_SC_ACHIEVEMENTS_LEFT")->showAndActivate();
	else
		gui->getElement("BTN_SC_ACHIEVEMENTS_LEFT")->hideAndDeactivate();
	if (_curPage >= static_cast<int>(_pages.size()) - 1 || _curPage == -1)
		gui->getElement("BTN_SC_ACHIEVEMENTS_RIGHT")->hideAndDeactivate();
	else
		gui->getElement("BTN_SC_ACHIEVEMENTS_RIGHT")->showAndActivate();
}

// CAchievementsController::OnUpdate (19693E)
void AchievementsController::onUpdate(uint32 elapsed) {
	FPGuiController::onUpdate(elapsed);
}

// CAchievementsController::OnShow (1977C8): the positions are floats there, the GUI has ints (D23)
void AchievementsController::onShow() {
	FPGuiController::onShow();
	_showAll = false;
	_curPage = 0;
	repopulatePages(true);
	GuiManager *gui = _scene->_guiManager.get();
	const float wide = static_cast<float>(g_ngi->_wideOfs);
	gui->getElement("BTN_SC_ACHIEVEMENTS_LEFT")->setPos(Common::Point(static_cast<int>(25.0f - wide * 0.5f), 270));
	gui->getElement("BTN_SC_ACHIEVEMENTS_RIGHT")->setPos(Common::Point(static_cast<int>(wide * 0.5f + 725.0f), 270));
	gui->getElement("BTN_SC_ACHIEVEMENTS_MENU")->setPos(Common::Point(static_cast<int>(-wide * 0.5f), 500));
	gui->getElement("BTN_SC_ACHIEVEMENTS_SHOW_ALL")->setPos(Common::Point(static_cast<int>(wide * 0.5f + 630.0f), 30));
	gui->getElement("BTN_SC_ACHIEVEMENTS_SHOW_REACHED")->setPos(Common::Point(static_cast<int>(wide * 0.5f + 630.0f), 30));
}

// CAchievementsController::OnHide (196C0E)
void AchievementsController::onHide() {
	cleanPages();
}

// CAchievementsController::OnRender (196A82)
void AchievementsController::onRender(Common::Point scroll) {
	if (_curPage != -1)
		_pages[_curPage]->onRender();
}

// CAchievementsController::OnMouseLKeyUp (196F74)
bool AchievementsController::onMouseLKeyUp(uint32 id, float x, float y) {
	if (_curPage != -1)
		_pages[_curPage]->onMouseLKeyUp(x, y);
	return true;
}

// CAchievementsController::OnGuiEvent (197518)
void AchievementsController::onGuiEvent(const Common::String &id, const Common::String &event) {
	if (event != "unpress")
		return;
	GuiManager *gui = _scene->_guiManager.get();
	if (id == "BTN_SC_ACHIEVEMENTS_LEFT") {
		if (_curPage > 0)
			_curPage--;
	} else if (id == "BTN_SC_ACHIEVEMENTS_RIGHT") {
		if (static_cast<uint>(_curPage) < _pages.size() - 1)
			_curPage++;
	} else if (id == "BTN_SC_ACHIEVEMENTS_MENU") {
		g_ngi->popScene();
	} else if (id == "BTN_SC_ACHIEVEMENTS_SHOW_ALL" || id == "BTN_SC_ACHIEVEMENTS_SHOW_REACHED") {
		const bool reachedOnly = _showAll;
		_showAll = !_showAll;
		repopulatePages(reachedOnly);
		if (_showAll) {
			gui->getElement("BTN_SC_ACHIEVEMENTS_SHOW_ALL")->hideAndDeactivate();
			gui->getElement("BTN_SC_ACHIEVEMENTS_SHOW_REACHED")->showAndActivate();
		} else {
			gui->getElement("BTN_SC_ACHIEVEMENTS_SHOW_ALL")->showAndActivate();
			gui->getElement("BTN_SC_ACHIEVEMENTS_SHOW_REACHED")->hideAndDeactivate();
		}
	}
	checkButtons();
}

} // End of namespace NGI

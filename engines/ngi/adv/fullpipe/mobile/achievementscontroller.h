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

#ifndef NGI_FULLPIPE_ACHIEVEMENTSCONTROLLER_H
#define NGI_FULLPIPE_ACHIEVEMENTSCONTROLLER_H

#include "common/array.h"
#include "common/str.h"

#include "ngi/adv/fullpipe/mobile/fpguicontroller.h"

namespace NGI {

namespace Fullpipe {

class Achievement;
class AchievementsPage;

/** CAchievementsController (0x24 bytes): SC_ACHIEVEMENTS, the achievements in pages of ten */
class AchievementsController : public FPGuiController {
	friend struct NGI::XmlCheck;

public:
	/** CAchievementsController::CAchievementsController (196B30) */
	explicit AchievementsController(int sceneId);
	/** CAchievementsController::~CAchievementsController (196BC8) */
	~AchievementsController() override;

	/** CAchievementsController::IsAchievementVisible (196B64) */
	bool isAchievementVisible(const Achievement *achievement, bool reachedOnly) const;
	/** CAchievementsController::CleanPages (196B96) */
	void cleanPages();
	/** CAchievementsController::RepopulatePages (1973E0): reachedOnly lists the reached ones */
	void repopulatePages(bool reachedOnly);
	/** CAchievementsController::CheckButtons (1970A0): no arrow past the first or last page */
	void checkButtons();

	void onUpdate(uint32 elapsed) override;
	void onShow() override;
	void onHide() override;
	void onRender(Common::Point scroll) override;
	bool onMouseLKeyUp(uint32 id, float x, float y) override;
	void onGuiEvent(const Common::String &id, const Common::String &event) override;

private:
	Common::Array<AchievementsPage *> _pages; // +16
	int _curPage = -1; // +28
	bool _showAll = false; // +32: all are listed, else the reached ones
};

} // End of namespace Fullpipe

} // End of namespace NGI

#endif // NGI_FULLPIPE_ACHIEVEMENTSCONTROLLER_H

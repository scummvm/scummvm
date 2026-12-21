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

#ifndef NGI_FULLPIPE_ACHIEVEMENTCONTROLLER_H
#define NGI_FULLPIPE_ACHIEVEMENTCONTROLLER_H

#include "common/str.h"

#include "ngi/adv/fullpipe/mobile/fpguicontroller.h"

namespace NGI {

class BitmapFont;
class PictureObject;

namespace Fullpipe {

class Achievement;

/** CAchievementController (0x2C bytes): SC_ACHIEVEMENT, the card of one achievement */
class AchievementController : public FPGuiController {
	friend struct NGI::XmlCheck;

public:
	/** CAchievementController::CAchievementController (196E3C) */
	explicit AchievementController(int sceneId);

	/** CAchievementController::SetAchievement (196AA0): the icon, the name and the text of the card */
	void setAchievement(Achievement *achievement);

	void onShow() override;
	void onHide() override;
	void onRender(Common::Point scroll) override;
	void onRenderBottom(Common::Point scroll) override;
	bool onMouseLKeyUp(uint32 id, float x, float y) override;
	void onGuiEvent(const Common::String &id, const Common::String &event) override;

private:
	PictureObject *_icon = nullptr; // +16
	PictureObject *_fbIcon = nullptr; // +20: PIC_SC_ACHIEVEMENT_FB_ICON of the scene
	Common::String _name; // +24
	Common::String _description; // +28
	const BitmapFont *_nameFont; // +32: impact_24.fnt
	const BitmapFont *_descriptionFont; // +36: impact_24_grey.fnt
	Achievement *_achievement = nullptr; // +40
};

} // End of namespace Fullpipe

} // End of namespace NGI

#endif // NGI_FULLPIPE_ACHIEVEMENTCONTROLLER_H

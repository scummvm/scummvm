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

#ifndef NGI_FULLPIPE_ACHIEVEMENTSPAGE_H
#define NGI_FULLPIPE_ACHIEVEMENTSPAGE_H

#include "common/array.h"
#include "common/str.h"

namespace NGI {

class BitmapFont;
class PictureObject;
class Scene;

namespace Fullpipe {

class Achievement;

/** CAchievementsPage (24 bytes): ten achievements of SC_ACHIEVEMENTS, two columns of five */
class AchievementsPage {
	friend struct NGI::XmlCheck;

public:
	/** CDrawableAchievement (32 bytes): an achievement with its icon and the box of its name */
	struct Drawable {
		Achievement *_achievement = nullptr; // +0
		PictureObject *_icon = nullptr; // +4: a copy of the icon, added to the scene
		PictureObject *_fbIcon = nullptr; // +8: a copy of PIC_SC_ACHIEVEMENTS_FB_ICON
		Common::String _name; // +12
		float _textLeft = 0; // +16
		float _textTop = 0; // +20
		float _textRight = 0; // +24
		float _textBottom = 0; // +28
	};

	/** The size of a CDrawableAchievement: RepopulatePages counts the page full by it */
	static const uint kDrawableSize = 32;

	/** CAchievementsPage::CAchievementsPage (196948) */
	explicit AchievementsPage(Scene *scene);

	/** CAchievementsPage::AddAchievement (197340) */
	void addAchievement(Achievement *achievement);
	/** The bytes of the list of the page (end - begin of the vector of the original) */
	uint size() const { return _drawables.size() * kDrawableSize; }

	/** CAchievementsPage::OnShow (196C18): the icons are copied into the scene and laid out */
	void onShow();
	/** CAchievementsPage::OnHide (196970): the copies leave the scene */
	void onHide();
	/** CAchievementsPage::OnRender (1969C2) */
	void onRender();
	/** CAchievementsPage::OnMouseLKeyUp (196F14): a tap on an icon opens its card */
	void onMouseLKeyUp(float x, float y);

private:
	Common::Array<Drawable> _drawables; // +4
	const BitmapFont *_font = nullptr; // +16: impact_24.fnt
	Scene *_scene; // +20
};

} // End of namespace Fullpipe

} // End of namespace NGI

#endif // NGI_FULLPIPE_ACHIEVEMENTSPAGE_H

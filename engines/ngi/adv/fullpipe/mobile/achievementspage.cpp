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
#include "ngi/scene.h"
#include "ngi/adv/fullpipe/constants.h"
#include "ngi/adv/fullpipe/mobile/achievementcontroller.h"
#include "ngi/adv/fullpipe/mobile/achievements.h"
#include "ngi/adv/fullpipe/mobile/achievementspage.h"

namespace NGI {

namespace Fullpipe {

// CAchievementsPage::CAchievementsPage (196948)
AchievementsPage::AchievementsPage(Scene *scene) : _scene(scene) {
}

// CAchievementsPage::AddAchievement (197340)
void AchievementsPage::addAchievement(Achievement *achievement) {
	Drawable drawable;
	drawable._achievement = achievement;
	_drawables.push_back(drawable);
}

// CAchievementsPage::OnShow (196C18)
void AchievementsPage::onShow() {
	BitmapFont *font = g_ngi->getFont("impact_24.fnt");
	font->loadPages(); // CFont::Load
	_font = font;
	for (uint i = 0; i < _drawables.size(); i++) {
		Drawable &drawable = _drawables[i];
		PictureObject *picture;
		if (drawable._achievement->_state == Achievement::kReached)
			picture = drawable._achievement->_icon;
		else
			picture = g_ngi->findScene(SC_COMMON)->findPictureObjectById(PIC_ACHIEVEMENT_0, 0);
		drawable._icon = new PictureObject(picture);
		drawable._icon->_scaleX = 0.7f;
		drawable._icon->_scaleY = 0.7f;
		drawable._icon->load();
		_scene->addPicture(drawable._icon);
		drawable._fbIcon = new PictureObject(_scene->findPictureObjectById(PIC_SC_ACHIEVEMENTS_FB_ICON, 0));
		drawable._fbIcon->load();
		_scene->addPicture(drawable._fbIcon);
		drawable._name = drawable._achievement->_name;
	}
	for (uint column = 0; column != 10; column += 5) {
		const float x = static_cast<float>(58 * column + 120);
		for (uint row = 0; row != 5; row++) {
			const uint index = column + row;
			if (index >= _drawables.size())
				continue;
			Drawable &drawable = _drawables[index];
			const float y = static_cast<float>(95 * row + 40);
			drawable._icon->setPositionF(x, y);
			drawable._fbIcon->setPositionF(x, y + 1.0f);
			drawable._textLeft = (x + drawable._icon->getSizeF().x) + 10.0f;
			drawable._textTop = y;
			drawable._textRight = x + 290.0f;
			drawable._textBottom = g_ngi->_gameVersion >= 202104 ? (y + 95.0f) - 25.0f : y + 95.0f;
		}
	}
}

// CAchievementsPage::OnHide (196970)
void AchievementsPage::onHide() {
	_font = nullptr;
	for (uint i = 0; i < _drawables.size(); i++) {
		Drawable &drawable = _drawables[i];
		if (drawable._icon) {
			drawable._icon->unload();
			drawable._icon->removeThis();
		}
		if (drawable._fbIcon) {
			drawable._fbIcon->unload();
			drawable._fbIcon->removeThis();
		}
	}
}

// CAchievementsPage::OnRender (1969C2)
void AchievementsPage::onRender() {
	for (uint i = 0; i < _drawables.size(); i++) {
		const Drawable &drawable = _drawables[i];
		drawable._icon->render(Common::Point());
		_font->print(g_ngi->_backgroundSurface, drawable._name, drawable._textLeft, drawable._textTop, drawable._textRight - drawable._textLeft,
			drawable._textBottom - drawable._textTop, BitmapFont::kAlignLeft, BitmapFont::kVerticalCenter);
		if (drawable._achievement->_isFB)
			drawable._fbIcon->render(Common::Point());
	}
}

// CAchievementsPage::OnMouseLKeyUp (196F14)
void AchievementsPage::onMouseLKeyUp(float x, float y) {
	for (uint i = 0; i < _drawables.size(); i++) {
		if (_drawables[i]._icon->visibleHit(x, y)) {
			Scene *card = g_ngi->findScene(SC_ACHIEVEMENT);
			static_cast<AchievementController *>(card->_controller.get())->setAchievement(_drawables[i]._achievement);
			g_ngi->pushScene(SC_ACHIEVEMENT);
			return;
		}
	}
}

} // End of namespace Fullpipe

} // End of namespace NGI

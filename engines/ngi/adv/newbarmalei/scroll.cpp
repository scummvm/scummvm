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
#include "ngi/adv/barmalei/cursor.h"
#include "ngi/adv/newbarmalei/scene.h"
#include "ngi/adv/newbarmalei/scroll.h"

namespace NGI {

namespace Newbarmalei {

using namespace Barmalei;

namespace {

// the margin of a side of the view where the cursor turns into an arrow
const int kEdgeMargin = 150;

int firstPictureWidth(Scene *scene) {
	if (!scene || scene->_pictureObjects.empty())
		return 0;

	return scene->_pictureObjects[0]->getFullSize().x;
}

}

// ScrollLimits_setRight (42B420)
void ScrollLimits::setRight(Scene *scene, bool extra) {
	const int width = firstPictureWidth(scene);

	_right = extra ? width + 100 : width - 50;
}

// ScrollLimits_init (42B4A0)
void ScrollLimits::init(Scene *scene, bool extra, bool wide) {
	_left = wide ? -100 : 50;
	setRight(scene, extra);
}

// ScrollLimits_getCursor (42B560)
int ScrollLimits::cursorAt(int x) const {
	const Common::Rect &view = g_ngi->_sceneRect;

	if (x > view.left + kEdgeMargin || view.left < _left) {
		if (x >= view.right - kEdgeMargin && view.right <= _right)
			return kCursorRight;

		return kCursorPointer;
	}

	return kCursorLeft;
}

} // End of namespace Newbarmalei

} // End of namespace NGI

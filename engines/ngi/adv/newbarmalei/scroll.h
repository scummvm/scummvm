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
#ifndef NGI_NEWBARMALEI_SCROLL_H
#define NGI_NEWBARMALEI_SCROLL_H

namespace NGI {

namespace Newbarmalei {

class Scene;

/** The edges that the view of a scene may scroll to, and the cursor that shows where it scrolls */
class ScrollLimits {
public:
	/** ScrollLimits_ctor (42B3E0) */
	ScrollLimits() {}

	/** ScrollLimits_setRight (42B420): the width of the first picture, +100 with extra, else -50 */
	void setRight(Scene *scene, bool extra);
	/** ScrollLimits_init (42B4A0): the left edge is 50, -100 with wide; the right one as setRight */
	void init(Scene *scene, bool extra, bool wide);
	/** ScrollLimits_getCursor (42B560): a CursorKind, the arrow of a side when the point is near it */
	int cursorAt(int x) const;

	/** [0] and [1] of the object */
	int _right = 0;
	int _left = 100;
};

} // End of namespace Newbarmalei

} // End of namespace NGI

#endif

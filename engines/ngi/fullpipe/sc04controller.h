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

#ifndef NGI_FULLPIPE_SC04CONTROLLER_H
#define NGI_FULLPIPE_SC04CONTROLLER_H

#include "ngi/fullpipe/fpcontroller.h"

namespace NGI {

/** Android: CSc04Controller. Only the parts that are ported: OnShow (the camera margins), OnRender (the arcade interface), CanSwipeMan,
 *  UpdateScroll and OnMouseLKeyUp (the ladder, the plank); the rest of the scene logic is still in scene04.cpp */
class Sc04Controller : public FPController {
public:
	explicit Sc04Controller(int sceneId) : FPController(sceneId) {}

	void onShow() override;
	void onRender(Common::Point scroll) override;
	bool onMouseLKeyUp(uint32 id, float x, float y) override;
	bool canSwipeMan(float x, float y) override;
	void skipArcade() override;
	void updateScroll() override;
};

} // End of namespace NGI

#endif // NGI_FULLPIPE_SC04CONTROLLER_H

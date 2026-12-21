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

#ifndef NGI_FULLPIPE_SC19CONTROLLER_H
#define NGI_FULLPIPE_SC19CONTROLLER_H

#include "ngi/adv/fullpipe/mobile/sc18controller.h"

namespace NGI {

namespace Fullpipe {

/** CSc19Controller: the other side of the big wheel */
class Sc19Controller : public Sc18Controller {
public:
	explicit Sc19Controller(int sceneId);
	~Sc19Controller() override;

	void onShow() override;
	void onHide() override;
	int getCursorType(float x, float y) override;
	void onUpdate(uint32 elapsed) override;
	bool onMouseLKeyUp(uint32 id, float x, float y) override;
	void onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) override;
};

} // End of namespace Fullpipe

} // End of namespace NGI

#endif // NGI_FULLPIPE_SC19CONTROLLER_H

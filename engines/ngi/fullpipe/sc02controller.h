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

#ifndef NGI_FULLPIPE_SC02CONTROLLER_H
#define NGI_FULLPIPE_SC02CONTROLLER_H

#include "ngi/fullpipe/fpcontroller.h"

namespace NGI {

/** Android: CSc02Controller. Only the parts that are ported: the camera margins and the tutorials, OnMessage and OnMouseLKeyUp (the egg); the rest of the scene logic is in scene02.cpp */
class Sc02Controller : public FPController {
public:
	explicit Sc02Controller(int sceneId) : FPController(sceneId) {}
	void onShow() override;
	void onHide() override;
	void onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) override;
	bool onMouseLKeyUp(uint32 id, float x, float y) override;
	void checkTutorial() override;

private:
	/** +216: the next tutorial of the scene, set to TUTORIAL_DO_EGG by OnShow */
	Common::String _tutorial;
	/** +236: the egg interaction INT_418 was started and has not ended (MSG_SC2_END_INTER) */
	bool _eggInteracting = false;
};


} // End of namespace NGI

#endif // NGI_FULLPIPE_SC02CONTROLLER_H

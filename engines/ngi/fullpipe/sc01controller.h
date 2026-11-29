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

#ifndef NGI_FULLPIPE_SC01CONTROLLER_H
#define NGI_FULLPIPE_SC01CONTROLLER_H

#include "ngi/fullpipe/fpcontroller.h"

namespace NGI {

/** Android: CSc01Controller. Only the parts that are ported: the camera margins and the tutorials; the rest of the scene logic is in scene01.cpp */
class Sc01Controller : public FPController {
public:
	explicit Sc01Controller(int sceneId) : FPController(sceneId), _tutorial("TUTORIAL_FIRST") {}
	void onShow() override;
	void onGuiEvent(const Common::String &id, const Common::String &event) override;
	bool isInventoryEnabled() override;
	void checkTutorial() override;

private:
	/** +216: the next tutorial of the scene, "UNDEF" when there is none */
	Common::String _tutorial;

	/** CFindQueue(QU_SC1_ENTER)->+56 != -1: the queue of the entrance runs */
	bool isEntranceQueueRunning() const;
};


} // End of namespace NGI

#endif // NGI_FULLPIPE_SC01CONTROLLER_H

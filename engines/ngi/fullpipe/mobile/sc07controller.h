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

#ifndef NGI_FULLPIPE_SC07CONTROLLER_H
#define NGI_FULLPIPE_SC07CONTROLLER_H

#include "ngi/fullpipe/mobile/fpcontroller.h"

namespace NGI {

struct BehaviorMove;

/** CSc07Controller (box, hatch, hooligan); sceneHandler07 runs the scene until wired */
class Sc07Controller : public FPController {
public:
	explicit Sc07Controller(int sceneId);
	~Sc07Controller() override;

	bool controllerRunsSceneLogic() const override { return true; }
	void onShow() override;
	int getCursorType(float x, float y) override;
	void onUpdate(uint32 elapsed) override;
	void onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) override;

	void doShowBox();
	void doHideBox();
	void doHideLuke(bool closing);
	void doOpenLuke();
	void doCloseLuke();

private:
	BehaviorMove *_hatchQueue = nullptr; // +216: the queue QU_HGN_OPENLUKE of the corner sitter
	int _hatchPercent = 0; // +220: its percent while the hatch is closed
	AniObject *_plusMinus = nullptr; // +224: ANI_PLUSMINUS (copy 1)
	AniObject *_luke = nullptr; // +228: ANI_LUKE
	AniObject *_box = nullptr; // +232: ANI_SC7_BOX
	AniObject *_hooligan = nullptr; // +236: ANI_HOOLIGAN
};

} // End of namespace NGI

#endif // NGI_FULLPIPE_SC07CONTROLLER_H

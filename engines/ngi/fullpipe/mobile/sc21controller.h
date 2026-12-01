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

#ifndef NGI_FULLPIPE_SC21CONTROLLER_H
#define NGI_FULLPIPE_SC21CONTROLLER_H

#include "ngi/fullpipe/mobile/fpcontroller.h"

namespace NGI {

/** CSc21Controller (giraffe, cleaners); sceneHandler21 runs the scene until wired */
class Sc21Controller : public FPController {
public:
	explicit Sc21Controller(int sceneId);
	~Sc21Controller() override;

	bool controllerRunsSceneLogic() const override { return true; }
	void onShow() override;
	int getCursorType(float x, float y) override;
	void onUpdate(uint32 elapsed) override;
	void onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) override;
	void updateScroll() override;

	void moveTheAss(uint32 elapsed);
	int trySwitchUp();

private:
	AniObject *_giraffe = nullptr; // +216: ANI_GIRAFFE_BOTTOM
	double _angle = 0.0; // +224: the swing of the hanging giraffe
	bool _swinging = false; // +232
	float _giraffeX = 0.0f; // +236: its center when it hangs
	float _giraffeY = 0.0f; // +240
};

} // End of namespace NGI

#endif // NGI_FULLPIPE_SC21CONTROLLER_H

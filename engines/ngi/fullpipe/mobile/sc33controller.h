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

#ifndef NGI_FULLPIPE_SC33CONTROLLER_H
#define NGI_FULLPIPE_SC33CONTROLLER_H

#include "ngi/fullpipe/mobile/fpcontroller.h"

namespace NGI {

/** CSc33Controller (mug, valves, cube); sceneHandler33 runs the scene until wired */
class Sc33Controller : public FPController {
public:
	explicit Sc33Controller(int sceneId);
	~Sc33Controller() override;

	bool controllerRunsSceneLogic() const override { return true; }
	void onShow() override;
	void onHide() override;
	int getCursorType(float x, float y) override;
	void onUpdate(uint32 elapsed) override;
	bool onMouseLKeyUp(uint32 id, float x, float y) override;
	void onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) override;
	void updateScroll() override;

	void onHandleDown();
	void turnVent(AniObject *vent);
	void onClickVent(AniObject *vent);
	void testKubikVents();
	void tryKubik();
	void onPour();
	void doTestMug(MessageQueue *queue);

private:
	bool _ventOpen[9]; // +215: the valves as the player left them (1 = right)
	bool _ventTarget[9]; // +224: the valves that let the cube pass
	int _ventX[9]; // +244: x of the valves
	AniObject *_mug = nullptr; // +280: ANI_MUG_33
	AniObject *_jettie = nullptr; // +284: ANI_JETTIE_FLOW
	AniObject *_kubik = nullptr; // +288: ANI_KUBIK
	int _kubikX = -1; // +292: x of the cube at the last test
	int _kubikTimer = 0; // +296: ms, the cube is tried at 36900
	bool _tryInteract = false; // +300: the hero walks to the mug, then the interaction starts
};

} // End of namespace NGI

#endif // NGI_FULLPIPE_SC33CONTROLLER_H

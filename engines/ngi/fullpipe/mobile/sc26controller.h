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

#ifndef NGI_FULLPIPE_SC26CONTROLLER_H
#define NGI_FULLPIPE_SC26CONTROLLER_H

#include "ngi/fullpipe/mobile/fpcontroller.h"

namespace NGI {

class PictureObject;

/** CSc26Controller (the pool and the five valves) */
class Sc26Controller : public FPController {
public:
	explicit Sc26Controller(int sceneId);
	~Sc26Controller() override;

	bool controllerRunsSceneLogic() const override { return true; }
	void onShow() override;
	int getCursorType(float x, float y) override;
	void onUpdate(uint32 elapsed) override;
	bool onMouseLKeyUp(uint32 id, float x, float y) override;
	void onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) override;

	void doHideChi();
	void doShowChi();
	void doHideVent();
	void doShowVent();
	void setAniState();
	void updatePool();
	void doSpinVent(AniObject *vent);
	void updateDrop();
	void doTestVent();
	bool onClickVent(AniObject *vent);

private:
	AniObject *_activeVent = nullptr; // +216: the valve that was clicked
	AniObject *_chi = nullptr; // +220: ANI_CHHI
	AniObject *_drop = nullptr; // +224: ANI_DROP_26
	PictureObject *_sockPicture = nullptr; // +228: PIC_SC26_SOCK
	AniObject *_sock = nullptr; // +232: ANI_SOCK_26
	AniObject *_vent = nullptr; // +236: ANI_VENT, then the valve of MSG_SC26_CLICKVENT
};

} // End of namespace NGI

#endif // NGI_FULLPIPE_SC26CONTROLLER_H

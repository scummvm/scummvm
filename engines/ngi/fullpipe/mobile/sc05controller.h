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

#ifndef NGI_FULLPIPE_SC05CONTROLLER_H
#define NGI_FULLPIPE_SC05CONTROLLER_H

#include "common/ptr.h"

#include "ngi/fullpipe/mobile/fpcontroller.h"
#include "ngi/fullpipe/floaters.h"

namespace NGI {

// CSc05Controller: hatch, handle, the frozen man; sceneHandler05 runs the scene until wired
class Sc05Controller : public FPController {
public:
	explicit Sc05Controller(int sceneId);
	~Sc05Controller() override;

	bool controllerRunsSceneLogic() const override { return true; }
	void onShow() override;
	void onHide() override;
	int getCursorType(float x, float y) override;
	void onKeyUp(uint32 key) override;
	void onUpdate(uint32 elapsed) override;
	void onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) override;

	void updateLastpush();
	void tryFly();
	void showHandle();
	void hideHandle();
	void makeManFlight();
	void openLuke();
	void closeLuke();
	void doOtmFeedback();
	void doTestLuke(MessageQueue *queue);

private:
	AniObject *_handle = nullptr; // +216: ANI_HANDLE
	uint32 _pushTime = 0; // +220: the time the hero pushed the handle, 0 when not
	AniObject *_wacko = nullptr; // +224: ANI_OTMOROZ
	AniObject *_hatch = nullptr; // +228: ANI_BIGLUK
	int _feedbackCount = 1; // +232: odd = the frozen man answers the push
	int _flyTimer = 0; // +236: the milliseconds since the last flies
	Common::ScopedPtr<FlyPack> _flyPack; // +240
};

} // End of namespace NGI

#endif // NGI_FULLPIPE_SC05CONTROLLER_H

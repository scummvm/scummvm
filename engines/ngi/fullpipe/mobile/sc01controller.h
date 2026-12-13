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

#include "ngi/fullpipe/mobile/fpcontroller.h"

namespace NGI {

class MctlLadder;
class PictureObject;

/** CSc01Controller: the first scene (tutorial, exits, skip button) */
class Sc01Controller : public FPController {
public:
	explicit Sc01Controller(int sceneId);

	void cleanXml() override;
	/** the scene logic is this controller's (D02), scenes.cpp does not hook sceneHandler0N */
	bool controllerRunsSceneLogic() const override { return true; }
	void onShow() override;
	void onGuiEvent(const Common::String &id, const Common::String &event) override;
	bool isInventoryEnabled() override;
	void checkTutorial() override;
	int getCursorType(float x, float y) override;
	void onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) override;
	void onKeyUp(uint32 key) override;
	void onRender(Common::Point scroll) override;

	/** CSc01Controller::CreateLadder (162510): no method of the class or of the game calls it */
	void createLadder();
	/** CSc01Controller::OnUTrubaClick (162574): runs the ladder interaction */
	void onUTrubaClick();

private:
	/** +216: the next tutorial of the scene, "UNDEF" when there is none */
	Common::String _tutorial;
	PictureObject *_osk = nullptr; // +220: PIC_SC1_OSK, shown by MSG_SC1_SHOWOSK
	PictureObject *_osk2 = nullptr; // +224: PIC_SC1_OSK2
	MctlLadder *_ladder = nullptr; // +228: made by CreateLadder, not deleted by the original
	bool _field232 = false; // +232: cleared by the constructor and OnShow, never read

protected:
	// +236 .. +248: the constructor sets them (491, 214, 591, 441), no method of the class reads them
	float _zoneLeft = 491;
	float _zoneTop = 214;
	float _zoneRight = 591;
	float _zoneBottom = 441;
	int _field252 = 0; // +252
	int _field256 = 0; // +256

private:
	/** CFindQueue(QU_SC1_ENTER)->+56 != -1: the queue of the entrance runs */
	bool isEntranceQueueRunning() const;
	void fixBreakerTarget(const Common::String &interactionId, MessageQueue *queue);
};


} // End of namespace NGI

#endif // NGI_FULLPIPE_SC01CONTROLLER_H

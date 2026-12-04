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

#ifndef NGI_FULLPIPE_SC22CONTROLLER_H
#define NGI_FULLPIPE_SC22CONTROLLER_H

#include "ngi/fullpipe/mobile/fpcontroller.h"

namespace NGI {

/** CSc22Controller (sack, stool, handle); sceneHandler22 runs the scene until wired */
class Sc22Controller : public FPController {
public:
	explicit Sc22Controller(int sceneId);
	~Sc22Controller() override;

	void cleanXml() override;
	bool canSwipeMan(float x, float y) override;
	bool controllerRunsSceneLogic() const override { return true; }
	void onShow() override;
	void onHide() override;
	int getCursorType(float x, float y) override;
	void onUpdate(uint32 elapsed) override;
	bool onMouseLKeyDown(uint32 id, float x, float y) override;
	bool onMouseLKeyUp(uint32 id, float x, float y) override;
	void onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) override;
	void updateScroll() override;

	void checkConditions();
	void doShowStool();
	void doHideStool();
	bool trySwitchUp() { return false; }
	bool trySwitchDown() { return false; }
	void onHandleDown();
	void onMouseDown();
	void onClickHandle(bool fromQueue);

private:
	bool _onStool = false; // +215: the hero stands on the stool
	int _handleCount = 0; // +216: how often the handle was pushed
	bool _craneEnabled = true; // +220: the crane queues of the sack are enabled
	AniObject *_sack = nullptr; // +224: ANI_MESHOK
	AniObject *_giraffe = nullptr; // +228: ANI_GIRAFFE_MIDDLE
	AniObject *_stool = nullptr; // +232: ANI_TABURETTE
	bool _busy = false; // +236: the hero works with the stool or the handle
	// +240: a pointer that the constructor and OnShow clear, never read, so no field
	bool _musicPlaying = false; // +244: the music of the coin slot plays
	bool _hammerKicked = false; // +245: the hammer hit the metal, the end of the music is due
};

} // End of namespace NGI

#endif // NGI_FULLPIPE_SC22CONTROLLER_H

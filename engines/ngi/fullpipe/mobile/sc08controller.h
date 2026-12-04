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

#ifndef NGI_FULLPIPE_SC08CONTROLLER_H
#define NGI_FULLPIPE_SC08CONTROLLER_H

#include "common/array.h"
#include "common/ptr.h"

#include "ngi/region.h"
#include "ngi/fullpipe/mobile/fpcontroller.h"
#include "ngi/fullpipe/floaters.h"

namespace NGI {

class GuiElement;

/** CSc08Controller (the conductor's baton scene), runs only when controllerRunsSceneLogic() */
class Sc08Controller : public FPController {
public:
	explicit Sc08Controller(int sceneId);
	~Sc08Controller() override;

	bool canSwipeMan(float x, float y) override;
	bool canShowHelp() override;
	void cleanXml() override;
	void skipArcade() override;
	void checkTutorial() override;
	bool controllerRunsSceneLogic() const override { return true; }
	void onShow() override;
	void onHide() override;
	void onKeyUp(uint32 key) override;
	void updateScroll() override;
	void onUpdate(uint32 elapsed) override;
	void onRender(Common::Point scroll) override;
	bool onMouseLKeyDown(uint32 id, float x, float y) override;
	bool onMouseLKeyUp(uint32 id, float x, float y) override;
	void onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) override;
	void onGuiEvent(const Common::String &id, const Common::String &event) override;
	int getCursorType(float x, float y) override;

	void vmyatsControlFunc(uint32 elapsed);
	void doStandup();
	void doHideDestructedLadder();
	void resumeFlight();
	void doManDryg();
	void switchToArcadeNow();
	void updateButtons(uint32 elapsed);
	void doSitdown();
	void doStep2();
	void doWinArcade();
	void endBatut();
	void doJumpoff();
	void countManRaising(uint32 elapsed);
	void startBatut();
	void switchLadder(bool ladderUp);
	void onMouseDownSitting(float x, float y);
	void doStep1();
	void countManFlight(uint32 elapsed);
	void readSettingsXml();

private:
	/** +214: the upsell scene was pushed (MSG_SC8_GETHIMUP), MSG_CLOSEUPSELL puts the man back */
	bool _upsellShown = false;
	/** +216: the next tutorial of the scene */
	Common::String _tutorial;
	float _gravity = 0; // +220: "g" of the MAN node of sc_8_settings.xml
	AniObject *_clock = nullptr; // +224: ANI_CLOCK_8
	AniObject *_batuta = nullptr; // +228: ANI_BATUTA
	AniObject *_vmyats = nullptr; // +232: ANI_VMYATS (the crumpled place where the man falls)
	GuiElement *_arrowUp = nullptr; // +236: BTN_ARROW_UP of the scene
	float _manSpeed = 0; // +240: vertical speed of the man (pixels per ms, negative goes up)
	bool _stairsVisible = true; // +244: the stairs are whole (the man bumps into them at y 280)
	bool _inAir = false; // +245: the man flies
	bool _flyingUp = false; // +246: the man is pulled up (MSG_SC8_GETHIMUP)
	bool _onBelly = false; // +247: the man lies on the ground
	int _snoringTimer = -1; // +248: the milliseconds until the baton snores
	uint32 _vmyatsTimer = 0; // +252: the time of VmyatsControlFunc, steps of 25 ms
	uint32 _flightTimer = 0; // +256: the time of CountManFlight, steps of 25 ms
	uint32 _arcadeTime = 0; // +260: ms of the arcade without a successful move (while _step is 1)
	Common::ScopedPtr<FlyPack> _flyPack; // +264
	Common::ScopedPtr<Region> _region; // +268: where the man has to push (0, 500, 800, 690)
	int _step = 1; // +272: the number of the step (the index of _stepSpeeds + 1)
	int _stepGrace = 0; // +276: 1 after a push: the next direction change takes no step back
	Common::Array<float> _stepHeights; // +280: 535 - i * 63.75 (read by nothing in the class)
	Common::Array<float> _stepSpeeds; // +292: the speed limits (VEL step of sc_8_settings.xml)
	bool _skipped = false; // +304: the arcade was skipped

	/** limit of the step speed (1 based step): the original reads the vector without a range check */
	float stepSpeed(int step) const;
};

} // End of namespace NGI

#endif // NGI_FULLPIPE_SC08CONTROLLER_H

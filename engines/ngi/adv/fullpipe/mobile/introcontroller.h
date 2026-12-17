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

#ifndef NGI_FULLPIPE_INTROCONTROLLER_H
#define NGI_FULLPIPE_INTROCONTROLLER_H

#include "ngi/adv/fullpipe/mobile/fpcontroller.h"

namespace NGI {

class AniObject;
class PictureObject;

namespace Fullpipe {


/** CScIntoController (0xF4 bytes): one for each of the two intro scenes, SC_INTRO1 and SC_INTRO2 */
class ScIntroController : public FPController {
public:
	/** CScIntoController::CScIntoController (198BB4) */
	explicit ScIntroController(int sceneId);

	void onShow() override;
	void onUpdate(uint32 elapsed) override;
	void onRender(Common::Point scroll) override;
	/** CScIntoController::OnRenderBottom (15ADCC, 202104): black over the whole screen */
	void onRenderBottom(Common::Point scroll) override;
	void onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) override;
	void onGuiEvent(const Common::String &id, const Common::String &event) override;
	void onKeyUp(uint32 key) override;
	bool onMouseLKeyUpTop(uint32 id, float x, float y) override;
	// CScIntoController::OnMouseLKeyDown, LKeyUp, RKeyDown, RKeyUp (198A2E..198A3A): all handled
	bool onMouseLKeyDown(uint32 id, float x, float y) override { return true; }
	bool onMouseLKeyUp(uint32 id, float x, float y) override { return true; }
	bool onMouseRKeyDown(uint32 id, float x, float y) override { return true; }
	bool onMouseRKeyUp(uint32 id, float x, float y) override { return true; }
	bool isInventoryEnabled() override { return false; }
	bool isInventoryRendered() override { return false; }
	int getCursorType(float x, float y) override { return 6; }

private:
	/** DoEndIntro (198C48), DoSwitchTo1 (198D1C), DoSwitchTo2 (1996A0), TryEndIntro (198DAC) */
	void doEndIntro();
	void doSwitchTo1();
	void doSwitchTo2();
	void tryEndIntro();

	PictureObject *_field216 = nullptr; // +216 (+220 is unused): never set, the paths that hide it are not reached
	PictureObject *_titlePicture = nullptr; // +224: PIC_IN1_GAMETITLE of SC_INTRO1
	AniObject *_man = nullptr; // +228: ANI_IN1MAN of SC_INTRO1
	uint32 _state = 0; // +232: the step of the intro (bits)
	uint32 _stage = 0; // +236: 1 the first part runs, 2 the second part was shown
	bool _needSleep = true; // +240
	bool _needGetup = false; // +241
	bool _restart = false; // +242: set by MSG_RESTART_GAME, never read
	bool _playSound = false; // +243
};

} // End of namespace Fullpipe

} // End of namespace NGI

#endif // NGI_FULLPIPE_INTROCONTROLLER_H

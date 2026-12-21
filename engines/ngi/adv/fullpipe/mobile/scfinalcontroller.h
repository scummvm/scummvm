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

#ifndef NGI_FULLPIPE_SCFINALCONTROLLER_H
#define NGI_FULLPIPE_SCFINALCONTROLLER_H

#include "ngi/adv/fullpipe/mobile/fpcontroller.h"

namespace NGI {

namespace Fullpipe {

/** CScFinalController (0xE4 bytes): the four scenes of the ending, SC_FINAL1 to SC_FINAL4 */
class ScFinalController : public FPController {
public:
	/** CScFinalController::CScFinalController (1982EC) */
	explicit ScFinalController(int sceneId);

	void onShow() override;
	void onUpdate(uint32 elapsed) override;
	void onRender(Common::Point scroll) override;
	void onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) override;
	bool onMouseLKeyUp(uint32 id, float x, float y) override;
	bool onMouseLKeyDown(uint32 id, float x, float y) override;
	int getCursorType(float x, float y) override;
	bool isInventoryEnabled() override { return false; }
	bool isInventoryRendered() override { return false; }

private:
	// DoFallCoin (198324), DoEndFinal (198360), DoSwitchTo2..4 (1983CC..1983F4), DoStartFinal (19844C)
	void doFallCoin();
	void doEndFinal();
	void doSwitchTo2();
	void doSwitchTo3();
	void doSwitchTo4();
	void doStartFinal();

	int _lastCoinX = 0; // +216
	int _coinX = 0; // +220
	int _state = -1; // +224: -1 idle, 0 plays, 1 ended, 2 fades out
};

} // End of namespace Fullpipe

} // End of namespace NGI

#endif // NGI_FULLPIPE_SCFINALCONTROLLER_H

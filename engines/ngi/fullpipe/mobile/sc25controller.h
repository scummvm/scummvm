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

#ifndef NGI_FULLPIPE_SC25CONTROLLER_H
#define NGI_FULLPIPE_SC25CONTROLLER_H

#include "common/array.h"

#include "ngi/fullpipe/mobile/fpcontroller.h"

namespace NGI {

/** CSc25Controller (pool, board, beardeds); sceneHandler25 runs the scene until wired */
class Sc25Controller : public FPController {
public:
	explicit Sc25Controller(int sceneId);
	~Sc25Controller() override;

	bool controllerRunsSceneLogic() const override { return true; }
	void onShow() override;
	void onHide() override;
	int getCursorType(float x, float y) override;
	void onUpdate(uint32 elapsed) override;
	bool onMouseLKeyUp(uint32 id, float x, float y) override;
	void onRender(Common::Point scroll) override;
	void onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) override;
	void updateScroll() override;

	void onEnterMan();
	void tryPutBoard();
	void tryRowHand();
	void tryWater();
	void showBoardL();
	void showBoardLClose();
	void tryBackToTruba();
	void onManIdleOnboard();
	void doStopBeardeds();
	void cleanBeardeds();
	bool trySwitchUp();
	void tryRow();
	void tryBoardToTruba();
	void tryGetBoard(int itemId);
	void tryLadderUp();
	void tryBearded();
	void tryBoardToLadder();
	void doStartBeardeds();

private:
	AniObject *_water = nullptr; // +216: ANI_WATER25
	AniObject *_board = nullptr; // +220: ANI_BOARD25
	AniObject *_drop = nullptr; // +224: ANI_DROP_25
	Common::Array<AniObject *> _beardeds; // +228: copies of ANI_BEARDED_CMN
	bool _waterPresent = true; // +240
	bool _onBoard = false; // +241: the hero rides the board
	bool _boardSelectable = false; // +242
	bool _idleReady = false; // +243: OnManIdleOnboard may run
	bool _beardedsActive = false; // +244
	int _beardedTimer = 0; // +248
};

} // End of namespace NGI

#endif // NGI_FULLPIPE_SC25CONTROLLER_H

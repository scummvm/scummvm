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

#ifndef NGI_NEWROBINSON_MINIGAMES_BALLOON_H
#define NGI_NEWROBINSON_MINIGAMES_BALLOON_H

#include "ngi/adv/newrobinson/minigames/minigame.h"

namespace NGI {

namespace Newrobinson {

/** A mark on the ground (36 bytes at 1002EA90, 1002EA94): the place, pictures by size, the box */
struct BalloonMark {
	float _x = 200.0f;
	float _y = 200.0f;
	int _drawX = 0;
	int _drawY = 0;
	int _drawWidth = 0;
	int _drawHeight = 0;
	bool _visible = false;
	Common::Array<NgbPtr> _frames;
};

/** The balloon (160 bytes at 1002EAA4): the place, the wind and the movies of the flight */
struct BalloonCraft {
	float _x = 750.0f;
	float _y = 750.0f;
	float _windX = 0.0f;
	float _windY = 0.0f;
	/** The height that the balloon goes to */
	int _targetHeight = 0;
	/** The swing of the picture */
	int _swingX = 0;
	int _swingY = 0;
	int _stepX = 1;
	int _stepY = -1;
	int _count = 0;
	double _angle = 0.0;
};

/** The balloon (game 3): fly to the landing place and come down on it */
class Balloon : public MiniGame {
public:
	Balloon(Game &game, MiniGameMemory &memory, int param);

	enum Phase {
		kPhaseWait = 0,
		kPhaseTakeOff = 1,
		kPhaseLevel = 2,
		kPhaseUp = 3,
		kPhaseDown = 4,
		kPhaseLanding = 5
	};

	// Balloon_init (10001A90)
	void init() override;
	// Balloon_idle (100017D0)
	void idle() override;
	// Balloon_onKeyDown (100022D0)
	void keyDown(int key) override;
	// Balloon_onLButtonDown (100021B0)
	void leftButtonDown(const Common::Point &point) override;
	// the paint handler is MiniGame_paintTwoPalettes (10001FE0)
	void paint(const Common::Rect &clip) override { paintTwoPalettes(clip); }

	/** The state that the self tests read and set */
	BalloonCraft _craft;
	BalloonMark _start;
	BalloonMark _landing;
	int _phase = kPhaseTakeOff;
	/** The height now and the push of the burner (-2 to 2) */
	int _height = 0;
	int _throttle = 0;

private:
	ButtonGroup _buttons;
	Common::SharedPtr<MovieSlot> _ground;
	Common::SharedPtr<MovieSlot> _slotUp;
	Common::SharedPtr<MovieSlot> _slotDown;
	Common::SharedPtr<MovieSlot> _slotLevel;
	NgbPtr _landscape;
	int _landscapeY = 0;
	NgbPtr _dial[5];
	Common::Rect _boxes[3];
	SoundPtr _final;
	uint64 _last = 0;
	/** The flag of the burner movies (10029D70), where the landing started (10029D68, 10029D6C) */
	bool _burnerFlag = true;
	int _landStartY = -160;
	int _landStartHeight = -50;
	/** The place of the pictures of the dials (the HUD of the bar) */
	int _dialX[2] = { 358, 0 };
	int _dialY[2] = { -100, 48 };

	// Balloon_setPhase (10002C70)
	void setPhase(int phase);
	// Balloon_update (100027F0)
	void update();
	// Balloon_fly (10002DD0): the wind and the way of the balloon
	void fly();
	// Mark_project (10003270)
	void project(BalloonMark &mark);
	// Mark_draw (10003540)
	void drawMark(const BalloonMark &mark);
	// Balloon_Hud_draw (100037F0)
	void drawDials();
};

} // End of namespace Newrobinson

} // End of namespace NGI

#endif

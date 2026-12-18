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

#include "common/textconsole.h"

#include "ngi/ngi32vrt.h"
#include "ngi/adv/newrobinson/minigames/balloon.h"

namespace NGI {

namespace Newrobinson {

namespace {

enum {
	// the members of BALOON.DAT: the palette, the landscape, the buttons and dials, the bar palette,
	// the marks 12 to 19 (the start) and 20 to 27 (the landing)
	kMemberPalette = 0,
	kMemberLandscape = 1,
	kMemberButtons = 2,
	kMemberBarPalette = 11,
	kMemberStart = 12,
	kMemberLanding = 20,
	kFrames = 8,
	// the scripts of MINIGAME.SDT and the sound of MINIGAME.WDT
	kScriptGround = 0,
	kScriptDown = 1,
	kScriptUp = 2,
	kScriptLevel = 3,
	kSoundFinal = 6,
	kHeightMax = 550,
	kHeightMin = 50
};

// the three buttons of the bar (1002EA60)
const int kBoxes[3][4] = {
	{ 415, 408, 483, 465 }, { 490, 408, 558, 465 }, { 565, 408, 633, 465 }
};

} // End of anonymous namespace

Balloon::Balloon(Game &game, MiniGameMemory &memory, int param) : MiniGame(game, memory, param) {
}

void Balloon::init() {
	_height = 0;
	_throttle = 0;
	_burnerFlag = true;
	_landStartY = -160;
	_landStartHeight = -50;
	_last = 0;

	for (int i = 0; i < 3; i++)
		_boxes[i] = Common::Rect(kBoxes[i][0], kBoxes[i][1], kBoxes[i][2], kBoxes[i][3]);

	_craft = BalloonCraft();
	_start = BalloonMark();
	_landing = BalloonMark();

	openLibrary(_sdt, "minigame.sdt");

	NlLibrary lib(Common::Path("baloon.dat"));

	if (!lib.isOpen())
		error("Balloon: BALOON.DAT does not open");

	lib.load(kMemberPalette, _palette);
	lib.load(kMemberBarPalette, _barPalette);
	openLibrary(_wdt, "minigame.wdt");
	_landscape = picture(lib, kMemberLandscape);

	_ground.reset(new MovieSlot(*this));
	_slotDown.reset(new MovieSlot(*this));
	_slotUp.reset(new MovieSlot(*this));
	_slotLevel.reset(new MovieSlot(*this));

	if (_sdt) {
		_ground->loadScript(*_sdt, kScriptGround);
		_slotDown->loadScript(*_sdt, kScriptDown);
		_slotUp->loadScript(*_sdt, kScriptUp);
		_slotLevel->loadScript(*_sdt, kScriptLevel);
	}

	setPhase(kPhaseTakeOff);

	_buttons.load(lib, kMemberButtons, 3, _boxes);

	for (int i = 0; i < 5; i++)
		_dial[i] = picture(lib, kMemberButtons + 3 + 1 + i);

	if (_dial[2])
		_dial[2]->setOrigin(344, 8);

	if (_dial[3])
		_dial[3]->setOrigin(140, 36);

	for (int i = 0; i < kFrames; i++) {
		_landing._frames.push_back(picture(lib, kMemberLanding + i));
		_start._frames.push_back(picture(lib, kMemberStart + i));
	}

	_landing._x = 251.0f;
	_landing._y = 246.0f;
	_start._x = 763.0f;
	_start._y = 738.0f;
	_craft._x = _start._x;
	_craft._y = 738.0f;
	_final = loadSound(kSoundFinal, 2);

	_main.reset(new Vrt(0, 0, 640, 400, 0));
	_bar.reset(new Vrt(0, 400, 640, 80, Vrt::kFlagOrigin));
}

// Balloon_setPhase (10002C70): the movies of the new phase start where the balloon is
void Balloon::setPhase(int phase) {
	switch (phase) {
	case kPhaseWait:
		_craft._count = 120;
		_craft._swingY = 20;
		_slotUp->setOrigin(_craft._swingX, 20);
		break;

	case kPhaseLevel:
		if (_phase == kPhaseTakeOff) {
			_height = 412;
			_craft._targetHeight = 412;
			_craft._count = 3;
			_slotLevel->setOrigin(_craft._swingX, _craft._swingY);
			_slotLevel->start(0);
		} else if (_phase > kPhaseLevel && _phase <= kPhaseDown) {
			_slotLevel->start(0);
		}

		break;

	case kPhaseUp:
		_slotUp->setOrigin(_craft._swingX, _craft._swingY);
		_slotUp->start(0);
		break;

	case kPhaseDown:
		_slotDown->setOrigin(_craft._swingX, _craft._swingY);
		_slotDown->start(0);
		break;

	case kPhaseLanding:
		if (_phase != kPhaseDown) {
			_slotDown->setOrigin(_craft._swingX, _craft._swingY);
			_slotDown->start(0);
		}

		_landStartY = _craft._swingY;
		_landStartHeight = _height;
		break;

	default:
		break;
	}

	_phase = phase;
	_burnerFlag = true;
}

// Balloon_update (100027F0)
void Balloon::update() {
	switch (_phase) {
	case kPhaseWait:
		if (--_craft._count == 0)
			setPhase(kPhaseTakeOff);

		_slotUp->tick();
		break;

	case kPhaseTakeOff:
		_height += 15;
		_craft._swingY = 20 - 4 * (180 * _height / 550) / 3;
		_slotUp->setOrigin(_craft._swingX, _craft._swingY);
		_slotUp->tick();

		if (_height >= 412)
			setPhase(kPhaseLevel);
		else if (_slotUp->current() == 11)
			_slotUp->start(1);

		break;

	case kPhaseLevel:
		fly();

		if (_throttle > 0)
			setPhase(kPhaseUp);
		else if (_throttle < 0)
			setPhase(kPhaseDown);
		else
			_slotLevel->tick();

		break;

	case kPhaseUp: {
		fly();
		_slotUp->tick();

		const int frame = _slotUp->current();

		if (frame == 2 && _burnerFlag) {
			_burnerFlag = false;
			_craft._targetHeight += 32;

			if (_craft._targetHeight > kHeightMax)
				_craft._targetHeight = kHeightMax;
		} else if (frame == 11 && _throttle > 1) {
			_throttle--;
			_burnerFlag = true;
			_slotUp->start(1);

			if (_craft._targetHeight == kHeightMax) {
				_throttle = 0;
				setPhase(kPhaseLevel);
			}
		} else {
			const int finished = _slotUp->finishedCount();

			if (finished)
				_slotUp->setFinished(finished - 1);

			if (finished) {
				_throttle--;
				_burnerFlag = true;

				if (_throttle == 0 || _craft._targetHeight == kHeightMax) {
					_throttle = 0;
					setPhase(kPhaseLevel);
				} else if (_throttle < 0) {
					setPhase(kPhaseDown);
				}
			}
		}

		break;
	}

	case kPhaseDown: {
		fly();
		_slotDown->tick();

		const int frame = _slotDown->current();

		if (frame == 5 && _burnerFlag) {
			_craft._targetHeight -= 16;

			if (_craft._targetHeight < kHeightMin)
				_craft._targetHeight = kHeightMin;

			_burnerFlag = false;
		} else if (frame == 16 && _throttle < -1) {
			_throttle++;
			_burnerFlag = true;
			_slotDown->start(4);

			if (_craft._targetHeight == kHeightMin) {
				_throttle = 0;
				setPhase(kPhaseLevel);
			}
		} else {
			const int finished = _slotDown->finishedCount();

			if (finished)
				_slotDown->setFinished(finished - 1);

			if (finished) {
				_throttle++;
				_burnerFlag = true;

				if (_throttle == 0 || _craft._targetHeight == kHeightMin) {
					_throttle = 0;
					setPhase(kPhaseLevel);
				} else if (_throttle > 0) {
					setPhase(kPhaseUp);
				}
			}
		}

		break;
	}

	case kPhaseLanding:
		_height -= 2;
		_craft._swingY = (_landStartY - 20) * (_height + 201) / (_landStartHeight + 201) + 20;
		_slotDown->setOrigin(_craft._swingX, _craft._swingY);
		_slotDown->tick();

		if (_height <= -200)
			_state = kWon;

		break;

	default:
		break;
	}
}

// Balloon_fly (10002DD0): the height follows the target, the wind turns at the edges
void Balloon::fly() {
	if (_height < _craft._targetHeight)
		_height += 2;
	else if (_height > _craft._targetHeight)
		_height -= 2;

	const double angle = _craft._angle - static_cast<double>(_height) * 9.424777960766999 * -0.0018181818181818182;
	float sincos[2];

	ngiGetSinCos(angle, sincos);

	const float windY = sincos[1] - sincos[0];
	const float windX = sincos[1] + sincos[0];

	_craft._windX = windX;
	_craft._windY = windY;

	if (_craft._x < 30.0f && windX < 0.0f) {
		_craft._angle = _craft._angle - (angle - (windY <= 0.0f ? 2.0943951023926664 : 5.759586531579833));
	} else if (_craft._x > 970.0f && windX > 0.0f) {
		_craft._angle = _craft._angle - (angle - (windY <= 0.0f ? 2.617993877990833 : 5.235987755981666));
	}

	if (_craft._y < 30.0f && windY < 0.0f) {
		_craft._angle = _craft._angle - (angle - (windX < 0.0f ? 4.188790204785334 : 0.5235987755981666));
	} else if (_craft._y > 970.0f && windY > 0.0f) {
		_craft._angle = _craft._angle - (angle - (windX < 0.0f ? 3.665191429187167 : 1.0471975511963334));
	}

	const int noise = rand15() % 20;
	const double factor = (1.0 - static_cast<double>(noise) * -0.009999999776482582) * 0.3;
	const double newX = factor * _craft._windX + _craft._x;
	const float newY = static_cast<float>(factor * _craft._windY + _craft._y);

	_craft._x = static_cast<float>(newX);
	_craft._y = newY;

	if (_height <= 175 && ABS(static_cast<int>(newX - _landing._x)) < 50 && ABS(static_cast<int>(newY - _landing._y)) < 50) {
		setPhase(kPhaseLanding);
		playSound(_final);
	}

	if (--_craft._count < 0) {
		_craft._count = 3;

		if (_craft._swingY < -164 || _craft._swingY > -155)
			_craft._stepY = -_craft._stepY;

		_craft._swingY += _craft._stepY;

		if (_craft._swingX < -2 || _craft._swingX > 2)
			_craft._stepX = -_craft._stepX;

		_craft._swingX += _craft._stepX;
		_slotLevel->setOrigin(_craft._swingX, _craft._swingY);
		_slotUp->setOrigin(_craft._swingX, _craft._swingY);
		_slotDown->setOrigin(_craft._swingX, _craft._swingY);
	}
}

// Mark_project (10003270): the place and the size of a mark on the screen
void Balloon::project(BalloonMark &mark) {
	const int oldX = mark._drawX;
	const int oldY = mark._drawY;
	const int oldWidth = mark._drawWidth;
	const int oldHeight = mark._drawHeight;
	double height = _height;

	if (height < 50.0)
		height = 50.0;

	const double dx = mark._x - _craft._x;
	const double above = height - 50.0;
	const float floatAbove = static_cast<float>(above);
	const float floatDx = static_cast<float>(dx);
	const float floatDy = static_cast<float>(mark._y - _craft._y);
	const double distance = sqrt(above * above + dx * floatDx + floatDy * floatDy);
	const float range = static_cast<float>(500.0 - floatAbove * -0.6000000238418579);

	mark._visible = static_cast<double>(ABS(static_cast<int>(floatDx))) < range && static_cast<double>(ABS(static_cast<int>(floatDy))) < range;

	double ratio = (distance - 50.0) / (sqrt(500000.0) - 50.0);

	if (ratio > 0.85)
		ratio = 0.85;

	const double scale = 1.0 - ratio;
	const NgbPtr &base = mark._frames.empty() ? NgbPtr() : mark._frames[0];

	// auto-accepted crash guard: the frames of the mark have pictures in the original
	if (!base)
		return;

	mark._drawWidth = static_cast<int>(static_cast<double>(base->width()) * scale);

	const int height2 = static_cast<int>(static_cast<double>(base->height()) * scale);
	const int half = mark._drawWidth / 2;

	mark._drawHeight = height2;
	mark._drawX = static_cast<int>(static_cast<double>(half + 320) * floatDx / range + 320.0) - half;

	const int top = static_cast<int>(static_cast<double>(height2 - _landscapeY + 199) * floatDy / range + 400.0) - height2 / 2;

	mark._drawY = top;

	if (mark._visible) {
		if (top < _landscapeY + 200) {
			mark._drawY = _landscapeY + 200;
			mark._drawHeight = height2 + top - _landscapeY - 200;
		}

		if (oldX != mark._drawX || oldY != mark._drawY || oldWidth != mark._drawWidth || oldHeight != mark._drawHeight)
			_dirty = true;
	}
}

// Mark_draw (10003540): the picture of the nearest size, stretched
void Balloon::drawMark(const BalloonMark &mark) {
	if (!mark._visible || mark._drawHeight <= 0 || mark._drawWidth <= 0)
		return;

	int best = 0;
	int bestDistance = 1000;

	for (uint i = 0; i < mark._frames.size(); i++) {
		if (!mark._frames[i])
			continue;

		const int distance = ABS(mark._drawWidth - mark._frames[i]->width());

		if (distance < bestDistance) {
			bestDistance = distance;
			best = i;
		}
	}

	if (mark._frames.empty() || !mark._frames[best])
		return;

	_main->stretchNgb(*mark._frames[best], mark._drawX, mark._drawY, mark._drawWidth, mark._drawHeight);
}

// Balloon_Hud_draw (100037F0): the dials of the bar
void Balloon::drawDials() {
	if (_dial[3])
		_bar->putNgb(*_dial[3]);

	if (_dial[2])
		_bar->putNgb(*_dial[2]);

	_bar->setClipRect(140, 0, 270, 80);

	if (_dial[1]) {
		_dial[1]->setOrigin(_dialX[1], _dialY[1]);
		_bar->putNgb(*_dial[1]);
	}

	_bar->setClipRect(0, 0, 640, 80);

	if (_dial[0]) {
		_dial[0]->setOrigin(_dialX[0], _dialY[0]);
		_bar->putNgb(*_dial[0]);
	}

	_buttons.draw(*_bar);

	if (_dial[4]) {
		_dial[4]->setOrigin(static_cast<int>(5.0 - _craft._x * -0.127 - 2.0), static_cast<int>(8.0 - _craft._y * -0.06499999761581421 - 2.0));
		_bar->putNgb(*_dial[4]);
	}
}

// Balloon_idle (100017D0): every 1/100 s the flight goes on one step
void Balloon::idle() {
	if (_state)
		return;

	const uint64 now = counter();

	_now = _game.timeNow();

	if (now - _last <= _period)
		return;

	update();

	const int landscapeY = 120 * _height / 550 - 130;

	_ground->tick();
	_ground->setOrigin(0, landscapeY + 200);

	if (_landscapeY != landscapeY) {
		_landscapeY = landscapeY;

		if (_landscape)
			_landscape->setOrigin(0, landscapeY);

		_dirty = true;
	}

	project(_landing);
	project(_start);

	// the dials: the way of the wind and the height
	_dialY[0] = 210 * (_height - 550) / 500 + 37;
	_dialX[1] = static_cast<int>(83.0 - (atan2(static_cast<double>(_craft._windX), -static_cast<double>(_craft._windY)) - -3.141592653589) * 38.19718634206453);
	_last = now;

	if (!_dirty)
		return;

	if (_landscape)
		_main->putNgb(*_landscape);

	_ground->draw();
	drawMark(_landing);
	drawMark(_start);

	switch (_phase) {
	case kPhaseWait:
	case kPhaseTakeOff:
	case kPhaseUp:
		_slotUp->draw();
		break;

	case kPhaseLevel:
		_slotLevel->draw();
		break;

	case kPhaseDown:
	case kPhaseLanding:
		_slotDown->draw();
		break;

	default:
		break;
	}

	drawDials();
	_game.setPalette(_palette);
	_game.flush(*_main);
	_game.setPalette(_barPalette);
	_game.flush(*_bar);
	_dirty = false;
}

// Balloon_onKeyDown (100022D0): ESC, F1 and the burner keys (34, 35, 36 and 46 change nothing)
void Balloon::keyDown(int key) {
	switch (key) {
	case 27:
		_state = kCancelled;
		break;

	case 38:
		if (_phase >= kPhaseLevel && _phase <= kPhaseDown && _craft._targetHeight != kHeightMax && _throttle < 2)
			_throttle++;

		break;

	case 40:
		if (_phase >= kPhaseLevel && _phase <= kPhaseDown && _craft._targetHeight != kHeightMin && _throttle > -2)
			_throttle--;

		break;

	case 112:
		_dirty = true;
		break;

	default:
		break;
	}
}

// Balloon_onLButtonDown (100021B0): the three buttons of the bar: burner up, burner down, exit
void Balloon::leftButtonDown(const Common::Point &point) {
	for (int i = 0; i < 3; i++) {
		if (!_boxes[i].contains(point))
			continue;

		_buttons._pressed = i;

		if (i == 0) {
			if (_phase >= kPhaseLevel && _phase <= kPhaseDown && _craft._targetHeight != kHeightMax && _throttle < 2)
				_throttle++;
		} else if (i == 1) {
			if (_phase >= kPhaseLevel && _phase <= kPhaseDown && _craft._targetHeight != kHeightMin && _throttle > -2)
				_throttle--;
		} else {
			_state = kCancelled;
		}
	}
}

MiniGame *createBalloon(Game &game, MiniGameMemory &memory, int param) {
	return new Balloon(game, memory, param);
}

} // End of namespace Newrobinson

} // End of namespace NGI

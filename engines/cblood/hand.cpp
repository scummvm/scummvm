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
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include "cblood/hand.h"
#include "cblood/screen_controller.h"
#include "common/serializer.h"

namespace CBlood {

Hand::Hand(GameState &state, Resources &resources, Renderer &renderer)
	: _state(state),
	  _resources(resources),
	  _renderer(renderer),
	  _oldDest(Planar::kScreenBytes),
	  _top(Atari::kHandRest) {}

void Hand::initMotion() {
	HandMotion &motion = _state.handMotion;
	motion.gate = _resources.readU16(Atari::kHandGate);
	motion.delayX = _resources.readU16(Atari::kHandDelayX);
	motion.reloadX = _resources.readU16(Atari::kHandReloadX);
	motion.stepX = _resources.readU16(Atari::kHandStepX);
	motion.delayY = _resources.readU16(Atari::kHandDelayY);
	motion.reloadY = _resources.readU16(Atari::kHandReloadY);
	motion.stepY = _resources.readU16(Atari::kHandStepY);
}

void Hand::resetForLoad() {
	initMotion();
	active = _fixed = false;
	flags = held = pressed = 0;
	_animation = _mouseYFraction = 0;
	maxY = rows = kCockpitLimit;
	y = MIN(y, maxY);
	_oldHeight = -1;
}

bool Hand::consumeClick(HandButton button) {
	const bool clicked = (pressed & button) != 0;
	pressed &= ~button;
	return clicked;
}

void Hand::handleEvent(const Common::Event &event) {
	if (event.type == Common::EVENT_FOCUS_LOST || event.type == Common::EVENT_MAINMENU) {
		// UPCOM holds a synthetic press until the hand acknowledges the reply.
		if (!(flags & kHandLocked))
			held = 0;
		pressed = 0;
		_mouseYFraction = 0;
		return;
	}

	if (!active || (flags & kHandLocked))
		return;

	byte buttons = held;
	int dx = 0, dy = 0;

	switch (event.type) {
	case Common::EVENT_MOUSEMOVE:
		dx = event.relMouse.x;
		dy = scaleMouseY(-event.relMouse.y, _renderer.stretchBorder(), _mouseYFraction);
		break;
	case Common::EVENT_LBUTTONDOWN:
		buttons |= kHandLeft;
		break;
	case Common::EVENT_LBUTTONUP:
		buttons &= ~kHandLeft;
		break;
	case Common::EVENT_RBUTTONDOWN:
		buttons |= kHandRight;
		break;
	case Common::EVENT_RBUTTONUP:
		buttons &= ~kHandRight;
		break;
	default:
		return;
	}

	Startup::moveHand(x, y, maxY, held, pressed, dx, dy, buttons);
}

void Hand::restore() {
	_fixed = flags == kHandFixed;
	Startup::restoreHand(_renderer.screen, _saved, _oldDest, _fixed ? Startup::kFixedHeight : _oldHeight);
}

void Hand::update() {
	if (_fixed) {
		_height = Startup::kFixedHeight;
	} else {
		int drawY = y + (held ? 6 : 0);

		if (drawY > maxY)
			y = drawY = maxY;

		_oldHeight = MIN(drawY, rows);
		_oldDest = (Planar::kHeight - drawY) * Planar::kPitch + (x & ~15) / 2;
		_height = _oldHeight;
		_shift = x & 15;
	}

	_top = Atari::kHandRest;
	flags &= ~kHandPressed;

	if (held) {
		flags |= kHandPressed;
		_animation += 0x60;
		_top -= (_animation & 0x300) + 0x100;
	}

	const int savedRows = _height <= 15 ? _height + 1 : _height + 2;

	for (int row = 0; row < savedRows; ++row)
		memcpy(_saved + row * Planar::kMaskedPitch, _renderer.screen + _oldDest + row * Planar::kPitch,
				Planar::kMaskedPitch);
}

void Hand::draw() {
	Startup::mergeHand(
			_renderer.screen, nullptr, &_resources.bloodM[0], _oldDest, _height, _shift, _top);
	_state.handMotion.tick(x, y, maxY);
}

void Hand::syncScreen(Common::Serializer &s) {
	if (s.isSaving()) {
		// Save the background under the pointer without changing the displayed frame.
		Common::Array<byte> pixels(_renderer.screen, sizeof(_renderer.screen));
		Startup::restoreHand(pixels.data(), _saved, _oldDest, _oldHeight);
		s.syncBytes(pixels.data(), pixels.size());
	} else {
		s.syncBytes(_renderer.screen, sizeof(_renderer.screen));
		x = MIN(x, Planar::kHandMaxX);
		y = MIN(y, maxY);
	}
}

} // namespace CBlood

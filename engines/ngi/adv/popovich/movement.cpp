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

#include "ngi/ngi.h"
#include "ngi/messages.h"
#include "ngi/statics.h"
#include "ngi/adv/popovich/framework.h"

namespace NGI {

// StaticPhase_ctor (431DF0)
StaticPhase::StaticPhase(const Common::Path &name) : Texture(name, false) {
	_delay = 0;
	_countdown = 0;
	_messageNum = 0;
	_field_6A = 1;
}

// StaticPhase_setCommand (4320C0)
void StaticPhase::setCommand(Command *command) {
	_command.reset(command);

	if (command)
		command->_freeWithQueue = 0;
}

// Phase_ctor (432180)
Phase::Phase(const Common::Path &name) : StaticPhase(name) {
	_someX = 0;
	_someY = 0;
	_field_7C = 1;
	_field_7E = 0;
	_flags = 0;
}

// Phase_init (432620): vtable slot 9 of the phases, the picture and the defaults from its size
void Phase::init() {
	Texture::init();

	if (g_ngi->usesEngine2005()) {
		setDefaultRect();
		setDefaultXY();
	}
}

// Phase_getRect (432640)
const Common::Rect &Phase::getRect() {
	if (g_ngi->usesEngine2005() && !_bitmap)
		init();

	return _rect;
}

// Phase_getDefXY (432660)
Common::Point Phase::getDefXY() {
	if (g_ngi->usesEngine2005() && !_bitmap)
		init();

	return Common::Point(_someX, _someY);
}

// Phase_setDefaultRectBottomThird (432100)
void Phase::setDefaultRect() {
	const Dims size = getDimensions();
	const int top = 2 * size.y / 3;

	_rect = Common::Rect(0, top, size.x, top + size.y / 3);
}

// Phase_setDefXY (432150)
void Phase::setDefaultXY() {
	const Dims size = getDimensions();

	_someX = size.x / 2;
	_someY = size.y / 2;
}

// Statics_ctor (432770)
Statics::Statics(const Common::Path &name) : Phase(name) {}

// Movement_draw (433C20)
void Movement::draw(bool flipFlag, int angle, double scale, int mode) {
	if (!g_ngi->usesEngine2005()) {
		draw(flipFlag, angle);
		return;
	}

	const Common::Point anchor = getCurrDynamicPhaseXY();
	int x = _x - anchor.x;
	int y = _y - anchor.y;

	if (_curPhase->getPaletteData().size)
		g_ngi->_globalPalette = &_curPhase->getPaletteData();

	Common::ScopedPtr<Bitmap> bitmap;

	if (_currMovement)
		bitmap.reset(_curPhase->getPixelData()->reverseImage());
	else
		bitmap.reset(_curPhase->getPixelData()->reverseImage(false));

	// the flipped shadow and the rotation draw nothing
	if (flipFlag || angle)
		return;

	// dobrynya (433550) draws the movements at their size
	if (scale == 1.0 || !g_ngi->_game->scalesAnimations()) {
		bitmap->putDib(x, y, _curPhase->getPaletteData(), _curPhase->getAlpha());
		return;
	}

	const Dims size = _curPhase->getDimensions();

	x += static_cast<int>(static_cast<int64>(static_cast<double>(size.x) * (1.0 - scale) * 0.5));
	y += static_cast<int>(static_cast<int64>(static_cast<double>(size.y) * (1.0 - scale)));

	// the scaled picture is the unmirrored one, as in the original
	Bitmap *scaled = _curPhase->getTexture()->getScaledBitmap(scale, mode, true);

	if (scaled)
		scaled->putDib(x, y, _curPhase->getPaletteData(), _curPhase->getAlpha());
}

} // End of namespace NGI

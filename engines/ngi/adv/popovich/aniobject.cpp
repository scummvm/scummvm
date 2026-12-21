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
#include "ngi/statics.h"
#include "ngi/adv/popovich/framework.h"

namespace NGI {

// AniObject_getPos (436D20)
Common::Point AniObject::getPos() const {
	if (currMovement())
		return Common::Point(static_cast<int>(currMovement()->_x), static_cast<int>(currMovement()->_y));

	return Common::Point(static_cast<int>(_x), static_cast<int>(_y));
}

// AniObject_getPosX (436D40)
int AniObject::getPosX() const {
	if (currMovement())
		return static_cast<int>(currMovement()->_x);

	return static_cast<int>(_x);
}

// AniObject_getPosY (436D50)
int AniObject::getPosY() const {
	if (currMovement())
		return static_cast<int>(currMovement()->_y);

	return static_cast<int>(_y);
}

// AniObject_getMovementByIndex (4360C0)
Movement *AniObject::getMovementByIndex(int index) const {
	// guard: the original walks past the end of the list
	if (index <= 0 || index > static_cast<int>(_movements.size()))
		return nullptr;

	return _movements[index - 1];
}

// AniObject_stopMovementClearAnimEx (4353D0)
void AniObject::stopMovementClearAnimEx() {
	_animExFlag = 0;

	stopMovement();
}

// AniObject_render (435910): the statics and the movement as they are drawn, scaled by +152
void AniObject::renderScaled(int angle) {
	if (currMovement() && !(_flags & 0x20)) {
		currMovement()->draw(false, angle, _scale, _scaleMode);
		return;
	}

	Statics *statics = currStatics();
	const Common::Point anchor = statics->getDefXY();
	const Common::Point pos = getPos();

	// dobrynya (435010) draws the statics at their size
	if (_scale == 1.0 || !g_ngi->_game->scalesAnimations()) {
		statics->_x = pos.x - anchor.x;
		statics->_y = pos.y - anchor.y;
		statics->render(statics->_x, statics->_y, 0, angle);
		return;
	}

	const int scaledX = static_cast<int>(static_cast<int64>(static_cast<double>(anchor.x) * _scale));
	const int scaledY = static_cast<int>(static_cast<int64>(static_cast<double>(anchor.y) * _scale));
	const Dims size = statics->getDimensions();
	const int top = static_cast<int>(static_cast<int64>(static_cast<double>(scaledY) - static_cast<double>(size.y) * (1.0 - _scale) * 0.5));

	statics->_x = pos.x - scaledX;
	statics->_y = pos.y - top;

	Texture *texture = statics->getTexture();
	Bitmap *scaled = texture->getScaledBitmap(_scale, _scaleMode, currMovement() != nullptr);

	if (scaled)
		scaled->putDib(statics->_x, statics->_y, Palette(), 255);
}

} // End of namespace NGI

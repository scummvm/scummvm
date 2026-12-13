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
#include "ngi/gfx.h"
#include "ngi/adv/popovich/framework.h"

namespace NGI {

// Background_setBigPictureGrid (42F5B0)
void Background::setBigPictureGrid(uint xdim, uint ydim) {
	for (uint i = 0; i < _bigPictureArray.size(); i++)
		delete _bigPictureArray[i];

	_bigPictureArray.clear();
	_bigPictureXDim = xdim;
	_bigPictureYDim = ydim;
	_bigPictureArray.resize(xdim * ydim);
}

// Background_setBigPicture (42F680)
bool Background::setBigPicture(BigPicture *picture, uint x, uint y) {
	if (static_cast<int>(x) > static_cast<int>(_bigPictureXDim) - 1 || static_cast<int>(y) > static_cast<int>(_bigPictureYDim) - 1)
		return false;

	BigPicture *&slot = _bigPictureArray[y * _bigPictureXDim + x];

	delete slot;
	slot = picture;

	return true;
}

// Background_adoptGrid (42C120)
void Background::adoptGrid(Background *other) {
	for (uint i = 0; i < _bigPictureArray.size(); i++)
		delete _bigPictureArray[i];

	_bigPictureXDim = other->_bigPictureXDim;
	_bigPictureYDim = other->_bigPictureYDim;
	_bigPictureArray = other->_bigPictureArray;
	other->_bigPictureArray.clear();

	_palette.copy(other->_palette);
	other->_palette.size = 0;
}

} // End of namespace NGI

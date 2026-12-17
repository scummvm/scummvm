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
#include "ngi/behavior.h"
#include "ngi/gfx.h"
#include "ngi/scene.h"
#include "ngi/adv/fullpipe/mobile/highlight.h"

namespace NGI {

namespace Fullpipe {

// CHighlight::CHighlight (152564)
Highlight::Highlight(Scene *scene, int pictureId) {
	_picture = scene->findPictureObjectById(pictureId, 0);
	_time = 0;
}

// CHighlight::Update (15257E)
void Highlight::update(uint32 elapsed, bool active) {
	const int time = _time - (int)elapsed;
	if (abs(time) <= 200 && active)
		_time = time;
	else
		_time = 200;
	if (active && _time > 0)
		_picture->_flags |= 4;
	else
		_picture->_flags &= ~4;
}

} // End of namespace Fullpipe

} // End of namespace NGI

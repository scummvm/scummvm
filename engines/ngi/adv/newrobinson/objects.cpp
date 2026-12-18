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

#include "ngi/adv/newrobinson/newrobinson.h"

namespace NGI {

namespace Newrobinson {

// Object_start (40C3D0)
bool Object::start(Game &game, int scene) {
	if (_started)
		return false;

	Scene &place = game._scenes[scene];

	if (!_loaded && !load(game, place._lib, _name, _y, place._zPerGrid))
		return false;

	if (_hasScript) {
		_script.prepare(game, _script._name, _preloadFrames, place._lib);
		_script._currentFrame = 0;
		_script._timed = false;
		_script._loop = true;
		_script._playing = true;
	}

	_started = true;
	_loaded = true;

	return true;
}

// Object_update (40C540)
void Object::update(Game &game) {
	if (!_active || !_started)
		return;

	_draw._pending = false;

	if (_hasScript && !_finished)
		_script.update(game, _x, _y, 0, _draw);

	if (_finished == 1) {
		_active = 0;
		openGrid(game.scene());
	}
}

// Object_draw (40C610)
void Object::draw(Game &game) {
	if (!_draw._pending || !_active)
		return;

	if (_draw._ngb)
		game.scene()._ctx->putNgbWithShadow(*_draw._ngb);

	_draw._ngb.reset();
	_draw._pending = false;
}

// Object_stop (40C6B0)
void Object::stop() {
	if (_loaded && _started) {
		_started = false;

		if (_hasScript)
			_script.stop();
	}
}

// Object_unload (40C710)
void Object::unload() {
	if (!_loaded)
		return;

	_active = 0;
	_started = false;
	_loaded = false;

	if (_hasScript)
		_script.unload();

	_zones.clear();
	_name += "_Objdest";
}

// Object_openGrid (40C7F0)
void Object::openGrid(Scene &scene) {
	for (uint i = 0; i < _closedVert.size(); i++) {
		const int x = _x + _closedVert[i]._x;
		const int y = _y + _closedVert[i]._y;

		if (x < scene._gridColumns && y < scene._gridRows && x >= 0 && y >= 0)
			scene._grid[scene.gridIndex(x, y)]._closed = 0;
	}

	for (uint i = 0; i < _closedDir.size(); i++) {
		const int x = _x + _closedDir[i]._x;
		const int y = _y + _closedDir[i]._y;
		const int dir = _closedDir[i]._dir;

		// auto-accepted crash guard: the direction is not tested in the original
		if (x < scene._gridColumns && y < scene._gridRows && x >= 0 && y >= 0 && dir >= 0 && dir < 10)
			scene._grid[scene.gridIndex(x, y)]._dir[dir] = 0;
	}
}

} // End of namespace Newrobinson

} // End of namespace NGI

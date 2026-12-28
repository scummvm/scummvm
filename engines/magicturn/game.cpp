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

#include "common/util.h"

#include "magicturn/game.h"
#include "magicturn/gfx.h"

namespace MagicTurn {

Game::Game(Common::RandomSource &rnd, Audio::Mixer &mixer) : _player(_world, rnd), _soundManager(_world, mixer),
		_invertY(false), _stepCount(0), _cursor(Renderer::kOriginalWidth / 2, Renderer::kOriginalHeight / 2), _fadeLevel(0),
		_logoLevel(0), _textEffect(0), _noiseEffect(false) {
	// In the living room, until there are the scripts
	_world.getObject(World::kPlayer)->position.set(-4200.0f, -1400.0f, 3400.0f);
	moveCamera();
}

void Game::step(const Input &input) {
	_input = input;
	_stepCount++;
	moveCursor();
	_player.update(Player::Controls(_input, _invertY));
	moveCamera();
}

void Game::prepareFrame() {
	_world.updateRooms();
	_camera.update(*_world.getObject(World::kCamera));
	_soundManager.update();
}

void Game::moveCamera() {
	const Object &player = *_world.getObject(World::kPlayer);
	Object &camera = *_world.getObject(World::kCamera);
	camera.position = player.position;
	camera.setAngles(player.angles);
}

void Game::moveCursor() {
	const float kSensitivity = 1.5f;
	_cursor.setX(CLIP<float>(_cursor.getX() + _input.mouseX * kSensitivity, 0, Renderer::kOriginalWidth - 1));
	_cursor.setY(CLIP<float>(_cursor.getY() + _input.mouseY * kSensitivity, 0, Renderer::kOriginalHeight - 1));
}

} // End of namespace MagicTurn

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
#include "magicturn/serializer.h"

namespace MagicTurn {

Game::Game(Common::RandomSource &rnd, Audio::Mixer &mixer) : _rnd(rnd), _player(_world, rnd), _script(*this),
		_soundManager(_world, mixer), _playerControl(true), _cameraFollowsPlayer(true), _fastForward(false), _subtitles(true),
		_invertY(false), _finished(false), _stepCount(0), _frameCount(0),
		_cursor(Renderer::kOriginalWidth / 2, Renderer::kOriginalHeight / 2), _fadeLevel(0), _logoLevel(0), _textEffect(0),
		_noiseEffect(false) {
	_world.getObject(World::kPlayer)->position.set(-150.0f, -1063.0f, -4448.0f);
	// Let all the processes initialize themselves
	for (uint i = 0; i < Script::kSlowProcessInterval; i++)
		runScripts();
}

void Game::syncGame(Common::Serializer &s) {
	if (s.isLoading()) {
		_soundManager.stopAllSounds();
		_soundManager.stopMusic();
	}
	_world.syncGame(s);
	_player.syncGame(s);
	_readPathManager.syncGame(s);
	_textManager.syncGame(s);
	_script.syncGame(s);
	s.syncAsByte(_playerControl);
	s.syncAsByte(_cameraFollowsPlayer);
	s.syncAsByte(_fastForward);
	s.syncAsUint32LE(_stepCount);
	s.syncAsUint32LE(_frameCount);
	s.syncArray(_cursor.getData(), 2, Common::Serializer::FloatLE);
	s.syncAsSint32LE(_fadeLevel);
	s.syncAsSint32LE(_logoLevel);
	s.syncAsSint32LE(_textEffect);
	s.syncAsByte(_noiseEffect);
}

void Game::step(const Input &input) {
	const int kFastForwardTurns = 7;
	_input = input;
	_stepCount++;
	moveCursor();
	if (_playerControl)
		_player.update(Player::Controls(_input, _invertY));
	else
		_player.stop();

	int turns = 0;
	do {
		runScripts();
		turns++;
		if (_fastForward)
			_frameCount++;
	} while (_fastForward && turns < kFastForwardTurns);
}

void Game::prepareFrame() {
	_frameCount++;
	_world.updateRooms();
	_camera.update(*_world.getObject(World::kCamera));
	_soundManager.update();
}

void Game::runScripts() {
	_script.runProcesses();
	if (!_cameraFollowsPlayer)
		return;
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

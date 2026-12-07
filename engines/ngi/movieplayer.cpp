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

#include "common/archive.h"
#include "common/system.h"
#include "common/textconsole.h"

#include "ngi/ngi.h"
#include "ngi/dialogcontroller.h"
#include "ngi/messages.h"
#include "ngi/modal.h"
#include "ngi/movieplayer.h"
#include "ngi/pathmanager.h"
#include "ngi/scene.h"
#include "ngi/soundmanager.h"

namespace NGI {

// CMoviePlayer::CMoviePlayer (12613C): PP_Video_Init is the platform layer
MoviePlayer::MoviePlayer() {
}

// CMoviePlayer::~CMoviePlayer (126328): PP_Video_Uninitialize is the platform layer
MoviePlayer::~MoviePlayer() {
	stop();
}

// CMoviePlayer::Render (1261B0)
void MoviePlayer::render() {
	warning("STUB/untested: PP_Video_Render");
}

// CMoviePlayer::Pause (1261BA)
void MoviePlayer::pause() {
	if (_playing && !_starting)
		warning("STUB/untested: PP_video_Pause");
}

// CMoviePlayer::Resume (1261CE)
void MoviePlayer::resume() {
	if (_playing && !_starting)
		warning("STUB/untested: PP_video_Play");
}

// CMoviePlayer::FreeInterfaces (1261E2): PP_video_FreeInterfaces is the platform layer
void MoviePlayer::freeInterfaces() {
	_mediaEnded = false;
}

// CMoviePlayer::InitPlaying (1261F0)
bool MoviePlayer::initPlaying() {
	_starting = false;

	const Common::Path path = PathManager::makeVideoPath(_path, false);
	const float volume = static_cast<float>(g_ngi->getSoundSetting());

	// PP_Video_InitPlaying(path, volume, dontStretch): the movie code of the engine plays it whole
	warning("STUB/untested: PP_Video_InitPlaying %s (volume %g, dontStretch %d): the AVI player of the engine plays it", path.toString().c_str(), volume, _dontStretch);
	if (!SearchMan.hasFile(path))
		return false;

	ModalVideoPlayer player;
	player.play(path.toString().c_str());
	_mediaEnded = true;
	return true;
}

// CMoviePlayer::PlayMovie (12627C)
bool MoviePlayer::playMovie(const Common::String &name, bool dontStretch) {
	if (_playing)
		return false;

	if (_starting)
		return false;

	_path = name;
	_playing = true;
	_starting = true;
	_dontStretch = dontStretch;

	g_ngi->getCurrentScene()->dialogStop(0);
	g_ngi->_soundManager.pauseAll();
	return _playing;
}

// CMoviePlayer::Stop (1262BC)
void MoviePlayer::stop() {
	if (_playing && !_starting) {
		g_ngi->_soundManager.resumeInScene(g_ngi->getCurrentScene()->_sceneId);
		warning("STUB/untested: PP_video_Stop");
		freeInterfaces();
		_playing = false;
		_starting = false;
	}
}

// CMoviePlayer::PollGraphEvents (1262F2): PP_video_GetMediaEvent gives 1 at the end of the movie
void MoviePlayer::pollGraphEvents() {
	const int event = _mediaEnded ? 1 : 0;

	if (event == 1)
		stop();
}

// CMoviePlayer::OnKeyDown (126310)
void MoviePlayer::onKeyDown(uint32 key) {
	stop();
}

// CMoviePlayer::OnKeyUp (1261EA)
void MoviePlayer::onKeyUp(uint32 key) {
}

// CMoviePlayer::OnMouseLKeyDown (1261EC)
void MoviePlayer::onMouseLKeyDown(uint32 id, float x, float y) {
}

// CMoviePlayer::OnMouseRKeyDown (1261EE)
void MoviePlayer::onMouseRKeyDown(uint32 id, float x, float y) {
}

// CMoviePlayer::OnMouseLKeyUp (126318)
void MoviePlayer::onMouseLKeyUp(uint32 id, float x, float y) {
	stop();
}

// CMoviePlayer::OnMouseRKeyUp (126320)
void MoviePlayer::onMouseRKeyUp(uint32 id, float x, float y) {
	stop();
}

// CMoviePlayer::Update (126382)
bool MoviePlayer::update() {
	if (_playing) {
		if (_starting) {
			if (!initPlaying()) {
				freeInterfaces();
				_playing = false;
			}
		} else {
			pollGraphEvents();
			g_system->delayMillis(20); // PP_Sleep(20)
		}
	} else {
		stop();
	}

	return _playing;
}

} // End of namespace NGI

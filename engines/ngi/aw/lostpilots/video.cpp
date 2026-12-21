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

#include "common/system.h"

#include "graphics/managed_surface.h"
#include "video/avi_decoder.h"

#include "ngi/ngi.h"
#include "ngi/messages.h"
#include "ngi/aw/lostpilots/framework.h"
#include "ngi/adv/popovich/framework.h"

namespace NGI {

namespace Lostpilots {

// MoviePlayer_ctorDefault (487DC0)
CMoviePlayer::CMoviePlayer() : _playing(0), _opened(0), _decoder(nullptr), _frame(nullptr), _start(0), _onEnd(nullptr) {
	reset();
}

// MoviePlayer_ctor (487E60)
CMoviePlayer::CMoviePlayer(const Common::String &fileName, int start) : _playing(0), _opened(0), _decoder(nullptr),
		_frame(nullptr), _start(0), _onEnd(nullptr) {
	reset();

	_fileName = fileName;
	_start = start;
}

// MoviePlayer_dtor (487F00)
CMoviePlayer::~CMoviePlayer() {
	stop();
}

// MoviePlayer_reset (487FE0)
void CMoviePlayer::reset() {
	_playing = 0;
	_opened = 0;
	_start = 0;
	_onEnd = nullptr;

	releaseGraph();

	Popovich::soundLists_stopAll();
	g_ngi->stopAllSoundStreams();

	_start = 0;
}

// MoviePlayer_releaseGraph (4881C0)
void CMoviePlayer::releaseGraph() {
	delete _decoder;
	_decoder = nullptr;

	delete _frame;
	_frame = nullptr;
}

// MoviePlayer_stop (488310)
void CMoviePlayer::stop() {
	if (_playing) {
		if (_decoder)
			_decoder->stop();

		_playing = 0;
	}

	releaseGraph();

	_start = 0;
}

// MoviePlayer_openFile (488730): the graph with its renderer is the decoder; false on a failure
bool CMoviePlayer::openFile(const Common::String &fileName) {
	_decoder = new Video::AVIDecoder();

	if (!_decoder->loadFile(Common::Path(fileName))) {
		warning("CMoviePlayer::openFile: cannot open %s", transCyrillic(fileName));

		releaseGraph();

		return false;
	}

	_decoder->start();

	_playing = 1;
	_opened = 1;

	return true;
}

// MoviePlayer_pollEvents (488350): EC_COMPLETE is the end of the decoder, it also gives the frame
void CMoviePlayer::pollEvents() {
	if (!_decoder)
		return;

	if (_decoder->endOfVideo()) {
		_playing = 0;

		return;
	}

	if (!_decoder->needsUpdate())
		return;

	const Graphics::Surface *frame = _decoder->decodeNextFrame();

	if (!frame)
		return;

	const Graphics::PixelFormat &format = g_ngi->_backgroundSurface.format;
	Graphics::Surface *converted = frame->convertTo(format);

	if (!_frame)
		_frame = new Graphics::ManagedSurface();

	_frame->create(converted->w, converted->h, format);

	for (int y = 0; y < converted->h; y++)
		memcpy(_frame->getBasePtr(0, y), converted->getBasePtr(0, y), converted->w * format.bytesPerPixel);

	converted->free();
	delete converted;
}

// MoviePlayer_update (4880A0)
int CMoviePlayer::update(int ms) {
	if (_playing) {
		g_ngi->setCursor(0);

		pollEvents();

		g_system->delayMillis(20);
	} else if (_opened) {
		stop();

		if (_onEnd)
			_onEnd->postMessage();

		getProject()->removeModal(this, 1);
	} else if (!_fileName.empty() && _start) {
		if (!openFile(_fileName)) {
			_opened = 1;
			_playing = 0;
		}
	}

	return 0;
}

// MoviePlayer_onMessage (488150)
int CMoviePlayer::handleMessage(Command *cmd, int parId) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	if (cmd->_messageNum == kMsgLButtonDown || cmd->_messageNum == kMsgRButtonDown2004) {
		if (_playing)
			stop();

		return 1;
	}

	if (cmd->_messageNum != kMsgKeyDown)
		return 0;

	if (cmd->_param != 8 && cmd->_param != 10)
		return 0;

	if (_playing)
		stop();

	return 1;
}

// MoviePlayer_draw (4883C0): the frame fills the screen, without a movie the screen is cleared
int CMoviePlayer::draw(void *screenPtr) {
	Graphics::ManagedSurface &screen = g_ngi->_backgroundSurface;

	if (_opened && _playing) {
		if (_frame) {
			// From build 200605: the 720x576 frame is centered and not scaled over a black screen
			if (g_ngi->_gameVersion >= 200605) {
				screen.fillRect(Common::Rect(0, 0, screen.w, screen.h), screen.format.RGBToColor(0, 0, 0));
				screen.blitFrom(*_frame, Common::Point((screen.w - _frame->w) / 2, (screen.h - _frame->h) / 2));
			} else {
				screen.blitFrom(*_frame, Common::Point(0, 0));
			}
		}

		return 0;
	}

	screen.fillRect(Common::Rect(0, 0, screen.w, screen.h), screen.format.RGBToColor(0, 0, 0));

	return 0;
}

// MoviePlayer_vfn20 (488620)
int CMoviePlayer::load() {
	if (_playing)
		pollEvents();

	return _playing;
}

} // End of namespace Lostpilots

} // End of namespace NGI

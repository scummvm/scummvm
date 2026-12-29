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
 */

#include "common/system.h"
#include "common/textconsole.h"
#include "graphics/font.h"
#include "graphics/screen.h"
#include "harold/bcb/bcb.h"
#include "harold/bcb/cinema.h"
#include "video/avi_decoder.h"

namespace BCB {

void CinemaViewer::revealBackground() {
	const uint32 start = g_system->getMillis();
	for (int step = 0; step < 160 && _running && !_engine.shouldQuit(); ++step) {
		const uint32 elapsed = g_system->getMillis() - start;
		const uint32 deadline = (step + 1) * 1000 / 60;
		if (elapsed < deadline)
			wait(deadline - elapsed);
		const Common::Rect right(320 + step * 2, 0, 322 + step * 2, 480);
		const Common::Rect left(318 - step * 2, 0, 320 - step * 2, 480);
		_canvas.blitFrom(_background, right, Common::Point(right.left, 0));
		_canvas.blitFrom(_background, left, Common::Point(left.left, 0));
		present();
	}
}

void CinemaViewer::showPlayback() {
	if (!loadPlaylist())
		return;
	_heldScroll = 0;
	_pressedButton = -1;
	_releaseAction = 0;
	_page = kPlayback;
	_entry = 0;
	_paused = false;
	_thumbPosition = 0;
	_captionBackingRect = Common::Rect();
	_playlistEndTime = 0;
	_canvas.clear(_canvas.format.RGBToColor(0, 0, 0));
	present();
	if (_backgroundIndex)
		revealBackground();
	if (!_running || _engine.shouldQuit())
		return;
	if (!startMovie())
		stopPlayback();
}

bool CinemaViewer::startMovie(uint32 offset) {
	_video.reset();
	if (_entry >= static_cast<int>(_movies.size())) {
		_playlistEndTime = g_system->getMillis() + 1000;
		_thumbPosition = kTrackTravel;
		drawControls();
		present();
		return true;
	}
	const CinemaMovie &movie = _movies[_entry];
	const Common::String path = Common::String::format("movie/mov%04u.avi", movie.number);
	Common::SeekableReadStream *stream = _engine.createDiscReadStream(movie.disc, path.c_str());
	if (!stream) {
		warning("BCB Cinema: Missing disc %u file %s", movie.disc, path.c_str());
		return false;
	}
	_video.reset(new Video::AVIDecoder());
	_video->setSoundType(Audio::Mixer::kSFXSoundType);
	if (!_video->loadStream(stream)) {
		warning("BCB Cinema: Unable to decode disc %u file %s", movie.disc, path.c_str());
		_video.reset();
		return false;
	}
	_video->setOutputPixelFormat(_canvas.format);
	if (offset && !_video->seek(Audio::Timestamp(offset, 1000)))
		warning("BCB Cinema: Unable to seek %s to %u ms", path.c_str(), offset);
	loadCaptions(movie.number, movie.disc);
	_video->start();
	syncMoviePause();
	_thumbPosition = playbackPosition();
	drawControls();
	if (_paused || offset)
		updatePlayback(true);
	present();
	return true;
}

void CinemaViewer::stopPlayback() {
	_video.reset();
	_playlistEndTime = 0;
	_dragging = false;
	_paused = false;
	_pressedButton = -1;
	_releaseAction = 0;
	_page = kPlaylist;
	_entry = 0;
	drawSelection();
}

void CinemaViewer::seekMovie(int entry, uint32 offset) {
	if (_page != kPlayback)
		return;
	clearCaptions();
	_dragging = false;
	_playlistEndTime = 0;
	_entry = CLIP<int>(entry, 0, _movies.size());
	if (!startMovie(offset))
		stopPlayback();
}

void CinemaViewer::seekTimeline(int position) {
	position = CLIP<int>(position, 0, kTrackTravel);
	const uint32 time = uint64(position) * _movieStarts.back() / kTrackTravel;
	uint entry = 0;
	while (entry < _movies.size() && _movieStarts[entry + 1] <= time)
		++entry;
	seekMovie(entry, time - _movieStarts[entry]);
}

void CinemaViewer::togglePause() {
	if (!_video)
		return;
	_paused = !_paused;
	syncMoviePause();
	drawButton(_paused ? 23 : 22);
	present();
}

void CinemaViewer::syncMoviePause() {
	const bool paused = _paused || _enginePaused || _dragging || _releaseAction == 2;
	if (_video && _video->isPaused() != paused)
		_video->pauseVideo(paused);
}

int CinemaViewer::playbackPosition() const {
	const uint32 time = MIN(_movieStarts[_entry] + _video->getTime(), _movieStarts[_entry + 1]);
	return uint64(time) * kTrackTravel / _movieStarts.back();
}

Common::Rect CinemaViewer::thumbRect() const {
	const int x = kTrackStart + (_dragging ? _dragPosition : _thumbPosition);
	return Common::Rect(x, 440, x + kThumbWidth, 456);
}

void CinemaViewer::drawScrollbar() {
	const uint32 black = _canvas.format.RGBToColor(0, 0, 0);
	const uint32 white = _canvas.format.RGBToColor(255, 255, 255);
	const Common::Rect track(189, 440, 451, 456);
	_canvas.fillRect(track, _canvas.format.RGBToColor(190, 190, 190));
	_canvas.frameRect(track, black);
	const Common::Rect left(189, 440, 205, 456), right(435, 440, 451, 456);
	_canvas.fillRect(left, white);
	_canvas.fillRect(right, white);
	_canvas.frameRect(left, black);
	_canvas.frameRect(right, black);
	for (int i = 0; i < 4; ++i) {
		_canvas.vLine(194 + i, 448 - i, 448 + i, black);
		_canvas.vLine(445 - i, 448 - i, 448 + i, black);
	}
	const Common::Rect thumb = thumbRect();
	_canvas.fillRect(thumb, white);
	_canvas.frameRect(thumb, black);
	for (int i = 4; i <= 10; i += 3)
		_canvas.vLine(thumb.left + i, thumb.top + 4, thumb.bottom - 5, black);
}

void CinemaViewer::drawControls() {
	_canvas.blitFrom(_sheets[2], Common::Rect(0, 120, 262, 160), dialogOrigin());
	drawButton(20);
	drawButton(_paused ? 23 : 22);
	drawButton(24);
	drawScrollbar();
}

void CinemaViewer::clearCaptions() {
	if (_captionBackingRect.isEmpty())
		return;
	const Common::Rect area = _captionBackingRect;
	if (_backgroundIndex)
		_canvas.blitFrom(_background, area, Common::Point(area.left, area.top));
	else
		_canvas.fillRect(area, _canvas.format.RGBToColor(0, 0, 0));
	_captionBackingRect = Common::Rect();
}

bool CinemaViewer::drawCaptions() {
	if (!_video)
		return false;
	Common::U32String text;
	if (_srtLoaded) {
		if (!_srt.update(_video->getTime(), text))
			return false;
		clearCaptions();
	} else {
		if (_nextCaption >= _captions.size())
			return false;
		if (_video->getCurFrame() < _captions[_nextCaption].frame)
			return false;
		while (_nextCaption + 1 < _captions.size() && _captions[_nextCaption + 1].frame <= _video->getCurFrame())
			++_nextCaption;
		clearCaptions();
		const Caption &caption = _captions[_nextCaption++];
		text = caption.lines[0];
		if (!caption.lines[1].empty()) {
			text += '\n';
			text += caption.lines[1];
		}
	}
	if (text.empty())
		return true;
	const Common::Point movie = movieOrigin();
	const int left = movie.x + (400 - 336) / 2;
	const int top = movie.y + 208;
	// Leave room below the original text origin for Korean glyphs and shadows.
	const Common::Rect rect(left, top, left + 336, top + 76);
	_captionBackingRect = _engine.drawCaption(_canvas, Common::String(), text, rect, _srtLoaded, true);
	return true;
}

void CinemaViewer::updatePlayback(bool preview) {
	if (_playlistEndTime) {
		if (static_cast<int32>(g_system->getMillis() - _playlistEndTime) >= 0)
			stopPlayback();
		return;
	}
	if (!_video || (!preview && (_paused || _enginePaused || _dragging || _releaseAction == 2)))
		return;
	if (!preview && _video->endOfVideo()) {
		seekMovie(_entry + 1);
		return;
	}
	bool changed = false;
	if (preview || _video->needsUpdate()) {
		const int position = playbackPosition();
		if (_thumbPosition != position) {
			_thumbPosition = position;
			drawScrollbar();
			changed = true;
		}
		const Graphics::Surface *frame = _video->decodeNextFrame();
		if (frame) {
			const Common::Point origin = movieOrigin();
			_canvas.blitFrom(*frame, Common::Rect(frame->w, frame->h),
				Common::Rect(origin.x, origin.y, origin.x + 400, origin.y + 200));
			changed = true;
		}
	}
	const bool captionChanged = drawCaptions();
	if (!preview && (changed || captionChanged))
		present();
}

} // namespace BCB

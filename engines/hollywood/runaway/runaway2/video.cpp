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

#include "common/concatstream.h"
#include "common/config-manager.h"
#include "common/events.h"
#include "common/memstream.h"
#include "common/substream.h"
#include "common/system.h"
#include "graphics/cursorman.h"
#include "hollywood/runaway/runaway1/engine.h"
#include "hollywood/runaway/runaway2/engine.h"
#include "hollywood/runaway/video.h"
#include "video/bink_decoder.h"

namespace Hollywood {
namespace Runaway2 {

bool RunawayEngine::playMovie(uint index) {
#ifdef USE_BINK
	const Common::String name = index == 2 ? "DATAVI02.001" : Common::String::format("DATAVB%02u.001", index);
	Common::ScopedPtr<Common::File> file(new Common::File);
	Common::File book;
	byte header[1024];
	if (!file->open(Common::Path(name)) || file->size() < 1024 || file->size() > INT32_MAX ||
			file->read(header, sizeof(header)) != sizeof(header) || !book.open("DATAVC00.000") ||
			!restoreRunawayBinkHeader(book, name.c_str(), header))
		return false;
	Common::Array<Common::SharedPtr<Common::SeekableReadStream> > parts;
	parts.push_back(Common::SharedPtr<Common::SeekableReadStream>(new Common::MemoryReadStream(header, sizeof(header))));
	const uint32 size = file->size();
	parts.push_back(Common::SharedPtr<Common::SeekableReadStream>(new Common::SeekableSubReadStream(file.release(), sizeof(header), size, DisposeAfterUse::YES)));
	Video::BinkDecoder decoder;
	if (!decoder.loadStream(new Common::ConcatReadStream(parts)) || !decoder.setOutputPixelFormat(_screen.format))
		return false;
	switch (index) {
	case 0: decoder.setEndFrame(1538); break;
	case 1: decoder.setEndFrame(911); break;
	case 2: decoder.setEndFrame(169); break;
	case 14: decoder.setEndFrame(1172); break;
	case 19: decoder.setEndFrame(385); break;
	case 24: decoder.setEndFrame(382); break;
	}
	if (index == 19) {
		// Its four tracks are the front, center, LFE and surround mix.
		for (uint i = 1; i < decoder.getAudioTrackCount(); ++i)
			decoder.setAudioTrackMute(i, false);
	}
	CursorMan.showMouse(false);
	_screen.clear(0);
	_system->copyRectToScreen(_screen.getPixels(), _screen.pitch, 0, 0, _screen.w, _screen.h);
	if (index == 0)
		_audio.playMusic(3);
	decoder.start();
	bool skipped = false;
	while (!shouldQuit() && !skipped && !decoder.endOfVideo()) {
		Common::Event event;
		while (_eventMan->pollEvent(event)) {
			if ((event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START && (event.customType == Hollywood::RunawayEngine::kSkip ||
					event.customType == Hollywood::RunawayEngine::kCancelAction)) || event.type == Common::EVENT_RBUTTONDOWN) {
				skipped = true;
				break;
			}
		}
		if (!skipped && decoder.needsUpdate()) {
			const Graphics::Surface *frame = decoder.decodeNextFrame();
			const int number = decoder.getCurFrame() + 1;
			if (index == 0) {
				static const uint16 cueFrames[] = {19, 145, 235, 393, 540, 623, 783, 961, 1076, 1204, 1301, 1464};
				for (uint i = 0; i < ARRAYSIZE(cueFrames); ++i) {
					if (number == cueFrames[i])
						_audio.playEffect(150 + i);
				}
			}
			if (index == 1 && number == 695)
				_audio.playEffect(162);
			if (index == 14) {
				static const uint16 narration[] = {101, 531, 921};
				for (uint i = 0; i < ARRAYSIZE(narration); ++i) {
					if (number == narration[i]) {
						_speechIndex = _audio.findLine(kShelter * 10000U + 71000 + (5 + i) * 10);
						startLine();
					}
				}
				if (_speechIndex >= 0 && !_audio.speaking() && (int32)(_system->getMillis() - _speechEnd) >= 0)
					advanceSpeech();
			}
			if (frame && frame->w <= _screen.w && frame->h <= _screen.h) {
				if (index == 14 && ConfMan.getBool("subtitles")) {
					_screen.copyRectToSurface(*frame, (_screen.w - frame->w) / 2, (_screen.h - frame->h) / 2, Common::Rect(frame->w, frame->h));
					_screen.fillRect(Common::Rect(0, kRunawayViewportTop + kRunawayViewportHeight, _screen.w, _screen.h), 0);
					if (!_subtitle.empty())
						drawSubtitle(0);
					_system->copyRectToScreen(_screen.getPixels(), _screen.pitch, 0, 0, _screen.w, _screen.h);
				} else {
					_system->copyRectToScreen(frame->getPixels(), frame->pitch, (_screen.w - frame->w) / 2, (_screen.h - frame->h) / 2, frame->w, frame->h);
				}
				_system->updateScreen();
			}
		} else {
			_system->delayMillis(5);
		}
	}
	_audio.stopEffect();
	_audio.stopSpeech();
	_speechIndex = -1;
	_subtitle.clear();
	return true;
#else
	return false;
#endif
}

} // End of namespace Runaway2
} // End of namespace Hollywood

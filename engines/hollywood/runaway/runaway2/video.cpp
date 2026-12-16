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
#include "hollywood/runaway/runaway1/presentation.h"
#include "hollywood/runaway/runaway1/video.h"
#include "hollywood/runaway/runaway2/engine.h"
#include "hollywood/runaway/video.h"
#include "video/bink_decoder.h"

namespace Hollywood {
namespace Runaway2 {

#ifdef USE_BINK
namespace {

// The Windows demos use one-based frame numbers for the opening and its sound cues.
struct DemoMovieTiming {
	uint16 introFrames;
	uint16 introLogoFrames;
	uint16 cueFrames[12];
};

const DemoMovieTiming &movieTiming(Common::Language language) {
	static const DemoMovieTiming english = {1539, 170, {19, 145, 235, 393, 540, 623, 783, 961, 1076, 1204, 1301, 1464}};
	static const DemoMovieTiming french = {1458, 170, {19, 145, 240, 384, 548, 630, 785, 932, 1075, 1214, 1276, 1392}};
	static const DemoMovieTiming german = {1600, 264, {4, 120, 248, 443, 589, 677, 823, 987, 1123, 1284, 1392, 1534}};
	switch (language) {
	case Common::FR_FRA: return french;
	case Common::DE_DEU: return german;
	default: return english;
	}
}

} // End of anonymous namespace

bool RunawayEngine::openMovie(Video::BinkDecoder &decoder, const Common::String &name) {
	Common::ScopedPtr<Common::File> file(new Common::File);
	Common::File book;
	Common::SharedPtr<byte> header(new byte[1024], Common::ArrayDeleter<byte>());
	if (!file->open(Common::Path(name)) || file->size() < 1024 || file->size() > INT32_MAX ||
			file->read(header.get(), 1024) != 1024 || !book.open("DATAVC00.000") ||
			!restoreRunawayBinkHeader(book, name.c_str(), header.get()))
		return false;
	Common::Array<Common::SharedPtr<Common::SeekableReadStream> > parts;
	parts.push_back(Common::SharedPtr<Common::SeekableReadStream>(new Common::MemoryReadStream(header, 1024)));
	const uint32 size = file->size();
	parts.push_back(Common::SharedPtr<Common::SeekableReadStream>(new Common::SeekableSubReadStream(file.release(), 1024, size, DisposeAfterUse::YES)));
	if (!decoder.loadStream(new Common::ConcatReadStream(parts)) || !decoder.setOutputPixelFormat(_screen.format))
		return false;
	// The sound tracks are separate channels of a single surround mix.
	for (uint i = 1; i < decoder.getAudioTrackCount(); ++i)
		decoder.setAudioTrackMute(i, false);
	return true;
}
#endif

bool RunawayEngine::playTitle(const RoomGraphic &title, bool ending) {
	// Each frame adds one character. The original pauses before the first
	// letter of each new word, including in the closing title.
	static const struct {
		byte english[7];
		byte spanish[7];
	} breaks[] = {
		{{2, 9, 11, 14},       {2, 10, 12, 14}},
		{{2, 9},               {2, 9}},
		{{2, 9, 13, 15},       {2, 5, 11, 14, 17}},
		{{2, 4, 7, 12, 16, 19}, {2, 4, 10, 13, 17, 19}},
		{{2, 9, 11, 14},       {2, 7, 9}},
		{{2, 5, 12, 17, 19},   {2, 4, 10, 16, 19}},
		{{2, 4},               {}}
	};
	const auto &words = breaks[(ending ? kEpilogue : chapterNumber()) - 1];
	const byte *nextBreak = _strings.language() == Common::ES_ESP ? words.spanish : words.english;
	_screen.clear(0);
	const Common::Point origin(0, kRunawayViewportTop);
	for (uint i = 0; i < title.frameCount(); ++i) {
		const bool wordBreak = *nextBreak && i == *nextBreak;
		if (wordBreak)
			++nextBreak;
		const uint32 start = _system->getMillis();
		const uint32 delay = (wordBreak ? 2 : 1) * (100 + randomVariant(15) * 20);
		while (_system->getMillis() - start < delay) {
			if (skipPresentation())
				return false;
			_system->delayMillis(5);
		}
		_audio.playInventorySound(120 + randomVariant(4));
		title.draw(_screen, origin, i);
		present(_screen);
	}
	_audio.playInventorySound(126);
	const uint32 start = _system->getMillis();
	while (_system->getMillis() - start < 4000) {
		if (skipPresentation())
			return false;
		_system->delayMillis(5);
	}
	return true;
}

bool RunawayEngine::playMovie(uint index) {
#ifdef USE_BINK
	CursorMan.showMouse(false);
	if (!_demo && index == 10) {
		if (!playTitle(_graphics[28], false)) {
			skipChapterOneIntro();
			return true;
		}
		_audio.playMusic(5);
	}
	const Common::String name = _demo && index == 2 ? "DATAVI02.001" :
		Common::String::format("DATAV%c%02u.001", chapterFour() ? 'B' : 'A', index);
	Video::BinkDecoder decoder;
	if (!openMovie(decoder, name))
		return false;
	const DemoMovieTiming &timing = movieTiming(_strings.language());
	if (chapterFour()) {
		switch (index) {
		case 0: decoder.setEndFrame(timing.introFrames - 1); break;
		case 1: decoder.setEndFrame(911); break;
		case 2: decoder.setEndFrame(timing.introLogoFrames - 1); break;
		case 14: decoder.setEndFrame(1172); break;
		case 19: decoder.setEndFrame(385); break;
		case 24: decoder.setEndFrame(382); break;
		}
	} else if (index == 1) {
		decoder.setEndFrame(540);
	}
	_screen.clear(0);
	_system->copyRectToScreen(_screen.getPixels(), _screen.pitch, 0, 0, _screen.w, _screen.h);
	if (_demo && index == 0)
		_audio.playMusic(3);
	decoder.start();
	bool skipped = false;
	while (!shouldQuit() && !skipped && !decoder.endOfVideo()) {
		Common::Event event;
		while (_eventMan->pollEvent(event)) {
			if ((event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START && (event.customType == kSkip || event.customType == kCancelAction)) ||
					event.type == Common::EVENT_RBUTTONDOWN) {
				skipped = true;
				break;
			}
		}
		if (!skipped && decoder.needsUpdate()) {
			const Graphics::Surface *frame = decoder.decodeNextFrame();
			const int number = decoder.getCurFrame() + 1;
			if (_demo && index == 0) {
				for (uint i = 0; i < ARRAYSIZE(timing.cueFrames); ++i) {
					if (number == timing.cueFrames[i])
						_audio.playEffect(150 + i);
				}
			}
			if (_demo && index == 1 && number == 695)
				_audio.playEffect(162);
			uint32 line = 0;
			if (!chapterFour()) {
				line = chapterOneMovieLine(index, number);
			} else if (_demo && index == 14) {
				static const uint16 narration[] = {101, 531, 921};
				for (uint i = 0; i < ARRAYSIZE(narration); ++i) {
					if (number == narration[i])
						line = kShelter * 10000U + 71000 + (5 + i) * 10;
				}
			}
			if (line) {
				_speechIndex = _audio.findLine(line);
				startLine();
			}
			if (_speechIndex >= 0 && !_audio.speaking() && (int32)(_system->getMillis() - _speechEnd) >= 0)
				advanceSpeech();
			if (frame && frame->w <= _screen.w && frame->h <= _screen.h) {
				_screen.copyRectToSurface(*frame, (_screen.w - frame->w) / 2, (_screen.h - frame->h) / 2, Common::Rect(frame->w, frame->h));
				if ((!_demo || index == 14) && ConfMan.getBool("subtitles")) {
					_screen.fillRect(Common::Rect(0, kRunawayViewportTop + kRunawayViewportHeight, _screen.w, _screen.h), 0);
					if (!_subtitle.empty())
						drawSubtitle(0);
				}
				present(_screen);
			}
		} else {
			_system->delayMillis(5);
		}
	}
	if (skipped && !_demo && index == 10)
		skipChapterOneIntro();
	_audio.stopEffects();
	if (!skipped && !shouldQuit() && chapterFour() && !_demo && index == 19)
		_audio.playEffect(55);
	_audio.stopSpeech();
	_speechIndex = -1;
	_subtitle.clear();
	return true;
#else
	return false;
#endif
}

bool RunawayEngine::skipPresentation(bool allowSkipLine) {
	Common::Event event;
	while (_eventMan->pollEvent(event)) {
		if (allowSkipLine && _speechIndex >= 0 && event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START && event.customType == kSkip) {
			advanceSpeech();
			continue;
		}
		if (event.type == Common::EVENT_LBUTTONDOWN || event.type == Common::EVENT_RBUTTONDOWN ||
				(event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START &&
				(event.customType == kCancelAction || event.customType == kSkip || event.customType == kPauseMenu)))
			return true;
	}
	return shouldQuit();
}

bool RunawayEngine::playCredits() {
	Common::File file;
	Common::Array<byte> data;
	Graphics::ManagedSurface roll;
	RoomGraphic portraits;
	if (!file.open("RESOURCE.000") || !readRunawayIndexedChunk(file, 24, 312, 149, data))
		return false;
	const uint rollWidth = 400;
	const uint rollHeight = data.size() / (rollWidth * 2);
	if (rollHeight < kRunawayViewportHeight || rollHeight > INT16_MAX || !decodeRunawaySurface(data, rollWidth, rollHeight, roll) ||
			!readRunawayIndexedChunk(file, 24, 312, 150, data) ||
			!portraits.loadPackedAnimation(Common::move(data)) || portraits.frameCount() != 66)
		return false;
	// The pictures alternate at these musical cues, measured in milliseconds
	// since the preceding cue in the first credits track.
	static const uint16 beats[] = {
		10299, 386, 791, 897, 404, 791, 404, 521, 393, 783, 910, 779, 393, 386, 141, 123,
		129, 129, 398, 1693, 393, 1699, 386, 785, 2994, 393, 392, 1312, 387, 785, 914, 1037,
		2214, 270, 392, 129, 129, 393, 1037, 656, 392, 1693, 3398, 65, 66, 127, 131, 131,
		74, 170, 402, 785, 914, 393, 1171, 522, 386, 2748, 129, 264, 650, 386, 1049, 650,
		387, 393, 1312, 387, 1037, 1183, 1944, 399, 1299, 399, 382, 1316, 390, 1036, 1172, 1180,
		2470, 391, 1698, 399, 1701, 379, 781, 2996, 399, 399, 1291, 1180, 917, 1036, 2215, 272,
		645, 391, 1044, 654, 2088, 391, 765, 1008, 1031, 198, 74, 59, 133, 130, 130, 131,
		130, 393, 781, 914, 391, 778, 396, 521, 393, 388, 1333, 1018, 1039, 396, 1042, 653,
		388, 396, 1302, 393, 1042, 1171, 1565, 396, 1693, 390, 391, 1307, 396, 1039, 1174, 1172,
		260, 136, 419, 1599, 469, 1690, 441, 1642, 407, 1033, 255, 130, 124, 133, 391, 1701,
		393, 728, 396, 519, 396, 765, 906, 317, 1795, 2094, 2138, 2068, 2050, 378, 792, 906,
		405, 1161, 528, 405, 765, 915, 520, 642, 528, 141, 140, 115, 378, 405, 651, 651,
		378, 1716, 396, 1716, 1281, 110, 139, 123, 145, 134, 131, 1174, 907, 1566, 528, 378,
		792, 2991, 405, 1672, 405, 387, 1311, 404, 775, 2991, 405, 1029, 660, 396, 1681, 387,
		2987, 45, 51, 67, 60, 70, 65, 65, 131, 130, 136, 384, 1019, 683, 411, 370,
		1307, 395, 1028, 1159, 1209, 247, 131, 395, 386, 362, 921, 806, 378, 921, 387, 731,
		2130, 403, 131, 124, 131, 140,
	};
	SoundChannel music;
	const uint32 trackLength = _audio.playMenuSample(100, Audio::Mixer::kMusicSoundType, music, 128);
	bool firstTrack = true;
	uint32 nextBeat = beats[0];
	byte order[66];
	for (uint i = 0; i < ARRAYSIZE(order); ++i)
		order[i] = i;
	Common::Point positions[2];
	uint frames[2] = {};
	uint shown = 0;
	const uint32 start = _system->getMillis();
	while (!skipPresentation()) {
		const uint elapsed = _system->getMillis() - start;
		const uint scroll = MIN<uint>(roll.h - 600, elapsed / 40);
		if (elapsed >= (uint)(roll.h - 600) * 40 + 4000)
			break;
		if (firstTrack && elapsed >= trackLength) {
			_audio.playMenuSample(111, Audio::Mixer::kMusicSoundType, music, 128, true);
			firstTrack = false;
		}
		while (firstTrack && elapsed >= nextBeat) {
			const uint index = shown % ARRAYSIZE(order), side = shown % 2;
			SWAP(order[index], order[index + randomVariant(ARRAYSIZE(order) - index)]);
			frames[side] = order[index];
			const Common::Rect bounds = portraits.bounds(frames[side]);
			positions[side] = Common::Point(side ? 712 : 312 - bounds.right,
				kRunawayViewportTop + 32 + randomVariant(MAX(1, 536 - bounds.bottom)));
			++shown;
			nextBeat += shown < ARRAYSIZE(beats) ? beats[shown] : 1000;
		}
		_screen.clear();
		RunawayCredits::drawRoll(_screen, roll, scroll);
		for (uint i = 0; firstTrack && i < MIN(2U, shown); ++i)
			portraits.draw(_screen, positions[i], frames[i]);
		present(_screen);
		_system->delayMillis(10);
	}
	return true;
}

bool RunawayEngine::playPreviously() {
	// Each speech sample spans several panels. The last panel of a page
	// can already be turning while Brian starts the next part of his story.
	struct Page { uint16 last[10]; byte divisor; };
	static const Page pages[] = {
		{{11, 24, 37, 50}, 4}, {{63, 74, 88}, 3},
		{{100, 115, 145, 181}, 3}, {{192, 204, 217, 233, 241}, 5},
		{{256, 269, 285, 326}, 3}, {{337, 351, 362}, 3}, {{376, 387, 400}, 3},
		{{415, 430, 482}, 2}, {{491, 504, 518, 531, 542, 555, 569, 584, 596, 609}, 15}
	};
	RunawayVideo video;
	if (!video.load("DATAVT00.000") || video.frameCount() < 609)
		return false;
	const Common::Rect view(0, kRunawayViewportTop, kRunawayScreenWidth, kRunawayViewportTop + kRunawayViewportHeight);
	SoundChannel music, voice, effect;
	_audio.playMenuSample(95, Audio::Mixer::kMusicSoundType, music, 128);
	_screen.clear();
	video.draw(_screen, view);
	present(_screen);
	uint first = 0, page = 0, panel = 0, hold = 0;
	uint32 next = _system->getMillis() + 2000;
	while (!skipPresentation()) {
		const uint32 now = _system->getMillis();
		if ((int32)(now - next) < 0) {
			_system->delayMillis(10);
			continue;
		}
		if (page == ARRAYSIZE(pages))
			return true;
		const Page &p = pages[page];
		if (!panel) {
			const uint duration = _audio.playMenuSample(80 + page, Audio::Mixer::kSpeechSoundType, voice, 255);
			hold = duration / p.divisor;
		}
		const uint last = p.last[panel] - 1;
		_audio.playMenuSample(first == 145 || first == 285 || first == 430 ? 94 : 89 + randomVariant(5),
			Audio::Mixer::kSFXSoundType, effect, 160);
		const uint32 start = now;
		uint frame = first;
		do {
			frame = MIN(last, first + video.frameAtTime(_system->getMillis() - start));
			if (!video.decodeToFrame(frame))
				return false;
			video.draw(_screen, view);
			present(_screen);
			if (skipPresentation())
				return true;
			_system->delayMillis(10);
		} while (frame < last);
		next = _system->getMillis() + hold;
		first = last + 1;
		if (++panel == ARRAYSIZE(p.last) || !p.last[panel]) {
			// The longer page turns fill the pause after the last spoken panel.
			if (page == 2 || page == 4 || page == 7)
				next -= hold;
			panel = 0;
			if (++page == ARRAYSIZE(pages))
				next += 5000;
		}
	}
	return true;
}

bool RunawayEngine::playMenuPresentation(RunawayMenu::Command command) {
	_inMovie = true;
	const bool visible = CursorMan.showMouse(false);
	const bool ok = command == RunawayMenu::kPreviously ? playPreviously() : playCredits();
	CursorMan.showMouse(visible);
	_inMovie = false;
	return ok;
}

} // End of namespace Runaway2
} // End of namespace Hollywood

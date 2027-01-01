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

#include "hollywood/tnbt/engine.h"
#ifdef USE_BINK
#include "video/bink_decoder.h"
#endif

namespace Hollywood {
namespace NextBigThing {

// The movies of the narrator have three gestures. While he talks the first frames of one of them go round, the last
// ones bring him back to rest.
enum { kGestureLength = 75, kTalkingLength = 74, kFirstStopping = 71 };
// The second part of the dream has its own lines.
enum { kHintGroup = 90, kSecondDreamHintGroup };
// And its own steps, as if it were another chapter.
enum { kSecondDreamPart = 7 };

bool NextBigThingEngine::openHelpMovie(const char *name) {
#ifdef USE_BINK
	_helpMovie = Common::SharedPtr<Video::BinkDecoder>(new Video::BinkDecoder());
	return _helpMovie->loadFile(name) && _helpMovie->setOutputPixelFormat(_screen.format);
#else
	return true;
#endif
}

void NextBigThingEngine::showHelpFrame(uint frame) {
#ifdef USE_BINK
	const uint number = _helpGesture * kGestureLength + frame;
	if (_helpMovie->getCurFrame() + 1 != (int)number && !_helpMovie->seekToFrame(number)) {
		fail("Cannot seek to a movie frame");
		return;
	}
	if (const Graphics::Surface *image = _helpMovie->decodeNextFrame())
		_closeup.copyFrom(*image);
	if (_hintPicture.w)
		_closeup.simpleBlitFrom(_hintPicture, Common::Point(1150, 287));
	_helpFrame = frame;
#endif
}

void NextBigThingEngine::advanceHelp(uint elapsed) {
	// The movie has 24 frames a second, and follows the mouth of the narrator.
	const uint kMouthTime = GameAudio::kMouthTime;
	for (_helpTime += elapsed * 24; _helpTime >= 1000; _helpTime -= 1000) {
		const uint32 position = gameTime() - _speechStart;
		const byte mouth = _speaking ? _audio.mouth(position) : 0;
		switch (_narrator) {
		case kNarratorWaits:
			if (mouth) {
				_narrator = kNarratorTalks;
				showHelpFrame(_helpFrame + 1);
			}
			break;
		case kNarratorTalks:
			if (!_audio.mouth(position + 4 * kMouthTime) && !_audio.mouth(position + 5 * kMouthTime)) {
				_narrator = kNarratorStops;
				showHelpFrame(kFirstStopping);
			} else if (mouth != _audio.mouth(position - kMouthTime) || mouth != _audio.mouth(position + kMouthTime)) {
				showHelpFrame((_helpFrame + 1) % kTalkingLength);
			}
			break;
		default:
			_narrator = _helpFrame + 1 < kGestureLength ? kNarratorStops : kNarratorWaits;
			showHelpFrame((_helpFrame + 1) % kGestureLength);
			break;
		}
	}
}

void NextBigThingEngine::setHelpGesture(uint gesture) {
	// He keeps the gesture of the first line.
	if (!_helpMovie)
		_helpGesture = gesture;
}

uint NextBigThingEngine::countHint(byte step) {
	// How many times the player has asked for help at this point of the story.
	byte *flags = _state.flags;
	if (flags[kLastHint] < step) {
		flags[kLastHint] = step;
		flags[kHintCount] = 0;
		++_state.hints;
	}
	flags[kHintCount] = flags[kHintCount] < 255 ? flags[kHintCount] + 1 : 4;
	return flags[kHintCount];
}

void NextBigThingEngine::showHintPicture(uint picture) {
	// Where the pictures of each chapter start.
	static const byte pictures[] = {0, 25, 137, 50, 72, 151};
	ChunkArchive archive;
	if (!openArchive(archive, "RESOURCE.G01") || !loadPicture(archive, pictures[chapter() - 1] + picture, _hintPicture) ||
			!openHelpMovie("VX02.000"))
		fail("Cannot load the picture of a hint");
}

void NextBigThingEngine::sayHint(uint line) {
	if (!running())
		return;
	if (!_helpMovie && !openHelpMovie("VX01.000")) {
		fail("Cannot load the help");
		return;
	}
	_narrator = kNarratorWaits;
	showHelpFrame(0);
	inventoryLine(isSecondDream() ? kSecondDreamHintGroup : kHintGroup, line);
}

uint NextBigThingEngine::hint(byte step, uint line, uint picture, uint other) {
	// From the second time on there is a picture. Two pictures take turns.
	const uint count = countHint(step);
	if (count > 1 && picture)
		showHintPicture(count % 2 && other ? other : picture);
	sayHint(line);
	return count;
}

void NextBigThingEngine::showHelp() {
	byte *flags = _state.flags;
	_helpGesture = _helpTime = 0;
	const byte part = isSecondDream() ? (uint)kSecondDreamPart : chapter();
	if (flags[kHintChapter] != part)
		flags[kLastHint] = 0;
	switch (chapter()) {
	case 1: chapter1Hint(); break;
	case 2: chapter2Hint(); break;
	case 3: chapter3Hint(); break;
	case 4: chapter4Hint(); break;
	case 5: chapter5Hint(); break;
	case 6: chapter6Hint(); break;
	default: break;
	}
	flags[kHintChapter] = part;
	_helpMovie.reset();
	_hintPicture.free();
	_closeup.free();
}

} // End of namespace NextBigThing
} // End of namespace Hollywood

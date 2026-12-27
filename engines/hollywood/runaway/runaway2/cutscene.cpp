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

#include "hollywood/runaway/runaway2/cutscene.h"

#include "common/config-manager.h"
#include "common/system.h"
#include "graphics/cursorman.h"
#include "hollywood/debug.h"
#include "hollywood/runaway/runaway1/presentation.h"

namespace Hollywood {
namespace Runaway2 {

bool RunawayEngine::playPirateMovie(uint number) {
#ifdef USE_BINK
	bool result, skipped;
	{
		Cutscene scene(*this);
		result = scene.pirateMovie(number);
		skipped = scene.skipped();
	}
	if (number == 27) {
		_audio.roomSound();
		// The sound at the end of E27 continues into the cabin.
		if (result)
			_audio.playAt(30, 512, 0, 0, 255);
	}
	return result || skipped;
#else
	return false;
#endif
}

bool RunawayEngine::enterScene(uint entry) {
#ifdef USE_BINK
	switch (entry) {
	case 7000: case 9040: {
		_audio.stopRoomSound();
		{
			Cutscene scene(*this);
			if (!scene.chat(9022) && !scene.skipped())
				return false;
		}
		return shouldQuit() || loadRoom(7100);
	}
	case 2000: case 9050: {
		_audio.stopRoomSound();
		{
			Cutscene scene(*this);
			if (!scene.chat(9023) && !scene.skipped())
				return false;
		}
		return shouldQuit() || loadRoom(2010);
	}
	case 4000: case 5000:
		return loadRoom(entry == 4000 ? 4120 : 5010);
	case 5100: case 5110: case 5080: {
		_audio.stopRoomSound();
		{
			Cutscene scene(*this);
			if (!scene.pirateFinale(entry) && !scene.skipped())
				return false;
		}
		return shouldQuit() || enterScene(5081);
	}
	case 1000:
		return loadRoom(1103);
	case 6000:
		_done = true;
		return true;
	case 0: case 9000: case 9020: case 9010:
		if (!entry) {
			Cutscene scene(*this);
			if (!scene.logos() && !scene.skipped())
				return false;
			if (unlockedChapter()) {
				_done = true;
				return true;
			}
		}
		if (!shouldQuit()) {
			Cutscene scene(*this);
			if (!scene.intro(entry) && !scene.skipped())
				return false;
		}
		return shouldQuit() || loadRoom(1103);
	case 3000: case 9030: {
		_audio.stopRoomSound();
		{
			Cutscene scene(*this);
			if (!scene.chat(9021) && !scene.skipped())
				return false;
		}
		return shouldQuit() || loadRoom(3020);
	}
	case 5081: case 5840: case 5841: case 5820: case 5860: case 5821: {
		_audio.stopRoomSound();
		_done = true;
		if (entry == 5081) {
			Cutscene scene(*this);
			if (!scene.ending() && !scene.skipped())
				return false;
		}
		if (entry == 5081 && !shouldQuit() && !playCredits())
			return false;
		if (!shouldQuit()) {
			Cutscene scene(*this);
			if (!scene.epilogue(entry) && !scene.skipped())
				return false;
		}
		if (!shouldQuit() && _strings.language() == Common::ES_ESP) {
			Cutscene scene(*this);
			if (!scene.playMovie("I11.001") && !scene.skipped())
				return false;
		}
		if (!shouldQuit() && (entry == 5081 || entry == 5840))
			unlockChapter(kEpilogue);
		return true;
	}
	}
#endif
	return loadRoom(entry);
}

#ifdef USE_BINK

RunawayEngine::Cutscene::Cutscene(RunawayEngine &vm) :
		_vm(vm), _screen(vm._screen), _audio(vm._audio), _system(vm._system) {
	_audio.setListenerPosition(Common::Point(kRunawayScreenWidth / 2, 0));
	CursorMan.showMouse(false);
	_screen.clear();
}

RunawayEngine::Cutscene::~Cutscene() {
	stopSpeech();
	_audio.stopEffects();
	_vm.updateListener();
}

bool RunawayEngine::Cutscene::playing() {
	if (_skipped || _vm.skipPresentation(true)) {
		_skipped = true;
		return false;
	}
	if (_vm._speechIndex >= 0 && !_audio.speaking() && (int32)(_system->getMillis() - _vm._speechEnd) >= 0)
		_vm.advanceSpeech();
	return true;
}

void RunawayEngine::Cutscene::show() {
	if (_movie.getHeight() != _screen.h) {
		_screen.fillRect(Common::Rect(0, kRunawayViewportTop + kRunawayViewportHeight, _screen.w, _screen.h), 0);
		if (ConfMan.getBool("subtitles")) {
			if (!_vm._subtitle.empty())
				_vm.drawSubtitle(_color);
			else if (!_vm._backgroundText.empty())
				_vm.drawSubtitle(_vm._backgroundColor, _vm._backgroundText);
		}
	}
	_vm.present(_screen);
}

void RunawayEngine::Cutscene::black() {
	_screen.clear();
	show();
}

void RunawayEngine::Cutscene::fade(uint duration, bool fadeIn) {
	Graphics::ManagedSurface frame;
	frame.copyFrom(_screen);
	const uint32 start = _system->getMillis();
	while (playing()) {
		const uint elapsed = MIN<uint>(_system->getMillis() - start, duration);
		_screen.copyRectToSurface(frame, 0, 0, Common::Rect(frame.w, frame.h));
		dimRunawayViewport(_screen, fadeIn ? elapsed : duration - elapsed, duration);
		show();
		if (elapsed == duration)
			break;
		_system->delayMillis(10);
	}
}

void RunawayEngine::Cutscene::showFrame(uint32 &nextFrame, uint interval) {
	show();
	nextFrame += interval;
	const uint32 now = _system->getMillis();
	const int32 remaining = nextFrame - now;
	if (remaining > 0)
		wait(remaining);
	else if (remaining < -(int32)interval)
		nextFrame = now;
}

void RunawayEngine::Cutscene::wait(uint ms) {
	const uint32 start = _system->getMillis();
	while (_system->getMillis() - start < ms && playing())
		_system->delayMillis(5);
}

void RunawayEngine::Cutscene::stopSpeech() {
	_audio.stopSpeech();
	_vm._speechIndex = -1;
	_vm._subtitle.clear();
}

void RunawayEngine::Cutscene::startLine(uint line, byte color) {
	_color = color;
	const uint32 id = _scene * 10000U + line * 10;
	debugC(2, kDebugScene, "Runaway 2: cutscene speech %u", id);
	_vm._speechIndex = _audio.findLine(id);
	if (_clip == "C35.001") {
		switch (line) {
		case 5054: effect(128, 102); break;
		case 5055: effect(215, 204); break;
		case 5060: effect(216, 255, true); break;
		case 5062: _loop.stop(); break;
		case 5075: effect(217, 255); break;
		default: break;
		}
	}
	if (!_vm.startLine()) {
		warning("Runaway 2: missing cutscene dialogue %u", id);
		stopSpeech();
	}
}

void RunawayEngine::Cutscene::waitLine() {
	int displayed = -1;
	while (playing() && _vm._speechIndex >= 0) {
		if (displayed != _vm._speechIndex) {
			show();
			displayed = _vm._speechIndex;
		}
		_system->delayMillis(10);
	}
	if (displayed >= 0 && !_skipped)
		show();
}

void RunawayEngine::Cutscene::say(uint line, byte color) {
	if (playing()) {
		startLine(line, color);
		waitLine();
	}
}

void RunawayEngine::Cutscene::music(uint track, byte volume) {
	_audio.play(_musicBank, track, Audio::Mixer::kMusicSoundType, _music, volume);
}

void RunawayEngine::Cutscene::ambient(uint track, byte volume, bool loop) {
	_audio.play(_effectsBank, track, Audio::Mixer::kSFXSoundType, _ambient, volume, loop);
}

void RunawayEngine::Cutscene::effect(uint sample, byte volume, bool loop) {
	_audio.play(_effectsBank, sample, Audio::Mixer::kSFXSoundType, loop ? _loop : _effect, volume, loop);
}

bool RunawayEngine::Cutscene::openColonelMovie() {
	// The interviews in chapters 2 and 3 use the same three camera angles.
	static const Face faces[] = {
		{Common::Rect(120, 334, 305, 450), Common::Rect(227, 245, 298, 295), 36},
		{Common::Rect(120, 296, 300, 450), Common::Rect(227, 245, 298, 295), 36},
		{Common::Rect(340, 265, 550, 545), Common::Rect(460, 215, 535, 264), 36}
	};
	_poses = faces;
	return openMovie("C37.001") && openFaces("C37.000");
}

bool RunawayEngine::Cutscene::playMovie(const char *clip) {
	return openMovie(clip) && play(1, _movie.getFrameCount());
}

bool RunawayEngine::Cutscene::openMovie(const char *clip) {
	_clip = clip;
	debugC(2, kDebugScene, "Runaway 2: cutscene %s", clip);
	return playing() && _vm.openMovie(_movie, "DATAV" + _clip) && _movie.getWidth() == _screen.w &&
		(_movie.getHeight() == kRunawayViewportHeight || _movie.getHeight() == _screen.h);
}

bool RunawayEngine::Cutscene::openFaces(const char *clip, uint stride) {
	_faceStride = stride;
	return playing() && _vm.openMovie(_faces, Common::String("DATAV") + clip) && _faces.getWidth() == _screen.w &&
		_faces.getHeight() == kRunawayViewportHeight;
}

void RunawayEngine::Cutscene::movieSound(uint frame) {
	if (_clip == "C30.001" && frame == 330) {
		effect(54, 230);
	} else if (_clip == "C32.001") {
		switch (frame) {
		case 1:
			effect(80, 204);
			ambient(245, 153, false);
			break;
		case 34: case 595: ambient(247, 255, false); break;
		case 56: ambient(248, 255, false); break;
		case 61: effect(81, 204); break;
		case 161: ambient(252, 128, false); break;
		case 218: effect(83, 204); break;
		case 330: effect(82, 153); break;
		case 360: ambient(249, 255, false); break;
		case 382: ambient(251, 128, false); break;
		case 417: ambient(250, 204, false); break;
		case 437: effect(86, 255); break;
		case 438: ambient(245, 153, false); break;
		default: break;
		}
	} else if (_clip == "C37.001" && _scene == kArrival && (frame == 88 || frame == 97)) {
		_audio.playFootstep(7, 480, 0);
	} else if (_clip == "C37.001" && frame == 110) {
		// The two interviews share the movie but use different chapter sound banks.
		effect(_scene == kColonel ? 128 : 25);
	} else if (_clip == "G42.001") {
		if (frame == 1)
			effect(42, 128, true);
		if (frame == 360) {
			_loop.stop();
			effect(43);
		}
		if (frame == 395)
			effect(41);
	} else if (_clip == "G42.002") {
		if (frame == 18)
			effect(41);
		if (frame == 55)
			effect(42, 128, true);
		if (frame == 394)
			effect(40);
		if (frame == 412) {
			_loop.stop();
			effect(43);
		}
	} else if (_clip == "G46.001") {
		if (frame == 301)
			ambient(20, 64);
		if (frame == 302)
			music(12, 128);
	} else if (_clip == "G47.001") {
		// The chapter effects and the footfalls have separate frame cues.
		static const uint16 steps[][2] = {
			{40, 42}, {55, 53}, {70, 72}, {86, 84}, {100, 102}, {114, 116}, {128, 126}, {142, 140},
			{160, 162}, {175, 173}, {193, 191}, {207, 206}, {222, 223}, {238, 239}, {253, 254},
			{270, 271}, {284, 283}, {299, 298}, {315, 316}, {332, 333}, {349, 348}, {366, 367},
			{380, 381}, {396, 397}, {410, 411}
		};
		for (const auto &step : steps) {
			if (frame == step[0])
				_audio.playAt(15 + _vm.randomVariant(2), 900, 200, 20, 179);
			if (frame == step[1])
				_audio.playFootstepSample(0, 910, 150);
		}
	} else if (_clip == "G48.001" || _clip == "G48.002" || _clip == "G48.003") {
		if (frame == (_clip == "G48.001" ? 115U : 28U))
			effect(52);
		if (frame == (_clip == "G48.001" ? 129U : 39U)) {
			effect(50);
			_audio.playEffect(51);
		}
	} else if (_clip == "G49.001") {
		if (frame == 14) {
			_audio.playAt(53, 0, 0, 437, 255);
			_audio.playAt(54, 1024, 0, 437, 255);
		}
		if (frame == 18)
			effect(55);
		if (frame == 100)
			effect(56);
	} else if (_clip == "G55A.001") {
		if (frame == 38)
			music(13, 128);
		if (frame == 412)
			effect(50);
	} else if (_clip == "G55C.001") {
		switch (frame) {
		case 76:
			ambient(21, 128);
			effect(23, 77, true);
			break;
		case 924: music(12, 128); break;
		case 1214: _audio.playAt(140, 512, 0, 0, 255); break;
		case 1219: _audio.playAt(141, 0, 0, 0, 255); break;
		default: break;
		}
	} else if (_clip == "B25C.001" && frame == 117) {
		effect(154);
	} else if (_clip == "B26.001") {
		switch (frame) {
		case 370: _audio.playAt(166, 0, 0, 0, 255); break;
		case 789: ambient(165, 179); break;
		case 1572: music(9, 128); break;
		case 2815: effect(167); break;
		case 3207: music(10, 128); break;
		case 3557: ambient(26, 76); break;
		case 3713: ambient(25, 102); break;
		case 4063: music(12, 89); break;
		case 5070: music(13, 128); break;
		case 5166: music(11, 128); break;
		default: break;
		}
	} else if (_clip == "B64.001") {
		switch (frame) {
		case 5: case 97: case 339: effect(170); break;
		case 32: case 262: case 368: effect(172); break;
		case 170: effect(171); break;
		case 462: effect(173, 179); break;
		case 474: case 494: _audio.playFootstep(10, 512, 20); break;
		default: break;
		}
		static const uint16 leaving[] = {507, 522, 534, 546, 558, 572};
		static const uint16 returning[] = {588, 601, 614, 627, 640, 653, 667, 680, 694};
		for (uint i = 0; i < ARRAYSIZE(leaving); ++i) {
			if (frame == leaving[i])
				_audio.playFootstep(5, 512 - (int)i * 90, 20);
		}
		for (uint i = 0; i < ARRAYSIZE(returning); ++i) {
			if (frame == returning[i])
				_audio.playFootstep(5, -28 + (int)i * 110, 1000);
		}
	} else if (_clip == "D21.001") {
		if (frame == 240)
			music(11, 128);
		else if (frame == 500)
			music(12, 128);
	} else if (_clip == "D33.001") {
		if (frame == 86 || frame == 101)
			_audio.playFootstep(7, 512, 400);
		else if (frame == 182)
			_audio.playAt(138, 600, 400, 800, 102);
		else if (frame == 213)
			_audio.playAt(78, 600, 400, 0, 204);
	} else if (_clip == "D59.001") {
		if (frame == 2 || frame == 28)
			_audio.playAt(frame == 2 ? 104 : 103, 700, 100, 500, 255);
	} else if (_clip == "D57.001") {
		static const uint16 splashes[] = {
			2, 20, 44, 46, 66, 84, 93, 111, 127, 149, 165, 180, 206, 215, 220, 245, 256,
			274, 288, 307, 318, 348, 351, 375, 390, 404, 426, 446, 450, 468, 486, 495,
			512, 534, 547, 571, 581, 587, 608, 615, 626, 648, 660, 670, 689, 712, 722,
			750, 757, 779, 790, 805, 826, 842, 853, 868, 884, 897, 913, 931, 946, 969,
			983, 986, 1011, 1016, 1024, 1049, 1063, 1070, 1090, 1112, 1124, 1152, 1157, 1179, 1192
		};
		for (uint i = 0; i < ARRAYSIZE(splashes); ++i) {
			if (frame == splashes[i]) {
				_audio.playAt(115 + _vm.randomVariant(2), 600, -100, 100, 255);
				break;
			}
		}
	} else if (_clip == "I13.001") {
		if (frame == 1116)
			music(22, 102);
		if (frame == 1723)
			effect(117);
	} else if (_clip == "I14.001" && frame == 1843) {
		effect(112, 255);
	} else if (_clip == "E27.001") {
		if (frame == 1146) {
			_audio.play(_musicBank, 1, Audio::Mixer::kMusicSoundType, _music, 128, false, 18645);
			ambient(15, 153);
		}
		if (frame == 1456 || frame == 1465 || frame == 1502 || frame == 1515)
			_audio.playFootstep(5, 512, 0);
	} else if (_clip == "E70.001") {
		switch (frame) {
		case 59: _audio.playAt(120, 900, 100, 20, 255); break;
		case 64:
			for (uint sample = 121; sample <= 123; ++sample)
				_audio.playAt(sample, 1024, 100, 20, 255);
			break;
		case 78: _audio.playAt(125, 1000, 100, 20, 255); break;
		case 83: _audio.playAt(124, 1100, 100, 20, 255); break;
		case 89: _audio.playAt(126, 900, 100, 20, 255); break;
		case 115: _audio.playAt(127, 900, 100, 20, 255); break;
		case 152: _audio.playAt(125, 900, 100, 20, 102); break;
		}
	} else if (_clip == "E66.001") {
		if (frame == 9) effect(100);
		if (frame == 21) effect(110);
	} else if (_clip == "E60.001" && frame == 1584) {
		music(10, 102);
	} else if (_clip == "E68.001" && frame == 1) {
		effect(102);
	} else if (_clip == "E68.002" && frame == 438) {
		effect(170);
	} else if (_clip == "E68.003") {
		if (frame == 405 || frame == 444 || frame == 481 || frame == 583)
			effect(171);
		if (frame == 1114)
			effect(172, 230, true);
		if (frame == 1160)
			_music.setVolume(128);
		if (frame == 1356)
			_loop.stop();
	} else if (_clip == "E68.004" && frame == 416) {
		effect(173, 255, true);
	}
}

bool RunawayEngine::Cutscene::play(uint first, uint last, const Cue *cues, uint count, Transition transition) {
	if (!playing() || !first || first > last || last > _movie.getFrameCount())
		return false;
	// Resuming a held shot keeps its reference frames and buffered audio.
	if (_movie.getCurFrame() + 2 != (int)first && !_movie.seekToFrame(first - 1))
		return false;
	const int top = (_screen.h - _movie.getHeight()) / 2;
	_screen.clear();
	_movie.start();
	uint next = 0;
	uint fadeOut = 0;
	while (playing() && _movie.getCurFrame() + 1 < (int)last) {
		if (_movie.endOfVideo())
			return false;
		if (!_movie.needsUpdate()) {
			_system->delayMillis(5);
			continue;
		}
		const Graphics::Surface *frame = _movie.decodeNextFrame();
		if (!frame)
			return false;
		const uint number = _movie.getCurFrame() + 1;
		movieSound(number);
		// Cut to the close-up half a second after Sushi finishes her question.
		if (_clip == "E68.001" && first == 1 && next && _vm._speechIndex < 0)
			last = MIN(last, number + 12);
		if (next < count && number >= cues[next].frame && _vm._speechIndex < 0) {
			const Cue &cue = cues[next++];
			startLine(cue.line, cue.color);
		}
		_screen.copyRectToSurface(*frame, 0, top, Common::Rect(frame->w, frame->h));
		if (number - first < transition.fadeInFrames)
			dimRunawayViewport(_screen, number - first, transition.fadeInFrames);
		// The launch shots have extra footage for longer dubs. Start their
		// half-second fade only after the last line and cut once it finishes.
		if (transition.fadeOutFrame && number >= transition.fadeOutFrame && !fadeOut &&
				(!transition.earliestCut || (next == count && _vm._speechIndex < 0))) {
			fadeOut = number;
			if (transition.earliestCut)
				last = MIN(last, MAX<uint>(transition.earliestCut, fadeOut + 12));
		}
		if (fadeOut)
			dimRunawayViewport(_screen, 12 - MIN(number - fadeOut, 12U), 12);
		if (_clip == "I16.001" && number >= 2450)
			dimRunawayViewport(_screen, 2512 - number, 62);
		if (_clip == "E27.001") {
			// The chapter opener contains two shots with different fades.
			if (number >= 1120 && number <= 1145)
				dimRunawayViewport(_screen, 1145 - number, 25);
			else if (number >= 1146 && number < 1246)
				dimRunawayViewport(_screen, number - 1146, 100);
			else if (number >= 1492)
				dimRunawayViewport(_screen, 1517 - number, 25);
		}
		if (_clip == "E68.004" && number >= 606)
			dimRunawayViewport(_screen, 794 - number, 188);
		show();
		if (_clip == "E68.003" && (number == 818 || number == 858 || number == 897 || number == 1059)) {
			_movie.pauseVideo(true);
			waitLine();
			_movie.pauseVideo(false);
		}
	}
	_movie.stop();
	// If a dub runs long the original holds the shot until its last line.
	while (next < count && playing()) {
		waitLine();
		if (!_skipped) {
			const Cue &cue = cues[next++];
			startLine(cue.line, cue.color);
		}
	}
	if (_vm.chapterThree() && count)
		waitLine();
	return !_skipped;
}

bool RunawayEngine::Cutscene::drawFace(uint pose, uint base, bool eyes, byte expression) {
	const Common::Rect &rect = eyes ? _poses[pose].eyes : _poses[pose].mouth;
	if (rect.isEmpty())
		return true;
	// The portrait strips include blink frames and, in E66, two padding frames.
	const uint index = base + (expression < _faceStride ? expression : 0);
	if (index >= _faces.getFrameCount() || !_faces.seekToFrame(index))
		return false;
	const Graphics::Surface *face = _faces.decodeNextFrame();
	if (!face)
		return false;
	_screen.copyRectToSurface(*face, rect.left, rect.top + kRunawayViewportTop, rect);
	return true;
}

bool RunawayEngine::Cutscene::closeUp(uint frame, uint line, uint pose) {
	waitLine();
	if (!playing() || !frame || frame > _movie.getFrameCount() || _movie.getHeight() != kRunawayViewportHeight ||
			!_movie.seekToFrame(frame - 1))
		return false;
	const Graphics::Surface *still = _movie.decodeNextFrame();
	if (!still)
		return false;
	_screen.copyRectToSurface(*still, 0, kRunawayViewportTop, Common::Rect(still->w, still->h));
	// B26 packs several characters into the same shot. Their expressions
	// are stored relative to the still, with a different rectangle per actor.
	// Several Chapter 3 actors share one strip with separate face rectangles.
	// Brian and Lokelani share C35's second strip in the wide shot.
	const uint strip = _clip == "C35.001" && pose == 2 ? 1 : pose;
	const uint base = _clip == "B26.000" ? frame - 1 : _faces.getFrameCount() == _faceStride ? 0 : strip * _faceStride;
	startLine(line, _poses[pose].color);
	int mouth = -1, eyes = -1, displayed = -1;
	while (playing() && _vm._speechIndex >= 0) {
		const uint elapsed = _system->getMillis() - _vm._speechStart;
		const byte m = _audio.faceFrame(elapsed, false), e = _audio.faceFrame(elapsed, true);
		if ((mouth != m && !drawFace(pose, base, false, m)) || (eyes != e && !drawFace(pose, base, true, e)))
			return false;
		if (mouth != m || eyes != e || displayed != _vm._speechIndex) {
			mouth = m;
			eyes = e;
			displayed = _vm._speechIndex;
			show();
		}
		_system->delayMillis(10);
	}
	_screen.copyRectToSurface(*still, 0, kRunawayViewportTop, Common::Rect(still->w, still->h));
	return !_skipped;
}

bool RunawayEngine::Cutscene::openScene(const char *name, uint chunks) {
	_layers.clear();
	_layers.resize(chunks);
	return playing() && _archive.open(Common::Path(name), chunks, true);
}

bool RunawayEngine::Cutscene::loadBackground(uint chunk, uint width) {
	Common::Array<byte> pixels;
	return _archive.readVariableChunk(chunk, pixels) && decodeRunawaySurface(pixels, width, kRunawayViewportHeight, _background);
}

bool RunawayEngine::Cutscene::loadLayer(uint chunk, RoomGraphic::Format format) {
	return _layers[chunk].load(_archive, chunk, format);
}

void RunawayEngine::Cutscene::background(int camera) {
	_screen.copyRectToSurface(_background, 0, kRunawayViewportTop, Common::Rect(camera, 0, camera + _screen.w, kRunawayViewportHeight));
}

void RunawayEngine::Cutscene::layer(uint chunk, uint frame, int x) {
	_layers[chunk].draw(_screen, Common::Point(x, kRunawayViewportTop), frame, &_background);
}

#endif // USE_BINK

} // End of namespace Runaway2
} // End of namespace Hollywood

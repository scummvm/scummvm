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

#include "common/config-manager.h"
#include "common/debug.h"
#include "common/endian.h"
#include "common/file.h"
#include "common/fs.h"
#include "common/util.h"
#include "image/bmp.h"
#include "image/cgbi.h"
#include "image/png.h"

#include "hollywood/debug.h"
#include "hollywood/resource.h"
#include "hollywood/runaway/runaway1/engine.h"
#include "hollywood/runaway/runaway1/scenes/intro.h"
#include "hollywood/runaway/runaway1/presentation.h"
#include "hollywood/runaway/runaway1/video.h"

namespace Hollywood {
namespace {

// The native 10 ms timer (0x409140) advances the first logo track every
// fourth tick and the remaining tracks every second tick. The frame and
// lettering tracks retain the completed tracks underneath (0x44a940).
const uint kLogoFrameCounts[] = { 175, 48, 48 };
const uint kLogoFrameDelays[] = { 40, 20, 20 };
const uint kLogoTrackStarts[] = {
	0,
	(kLogoFrameCounts[0] - 1) * kLogoFrameDelays[0],
	(kLogoFrameCounts[0] - 1) * kLogoFrameDelays[0] + kLogoFrameCounts[1] * kLogoFrameDelays[1]
};
const uint kLogoAnimationDuration = kLogoTrackStarts[2] + (kLogoFrameCounts[2] - 1) * kLogoFrameDelays[2];
const uint kLogoHoldDuration = 2000;
const uint kLogoFadeDuration = 1000;
const uint kPublisherCardFadeDuration = 1000;
const uint kPublisherCardHoldDuration = 3000;
const uint kStoryFadeDuration = 500;
const uint kStoryHoldDuration = 40000;

} // End of anonymous namespace

void RunawayIntro::loadSplash(bool ios) {
	Common::File file;
	Common::ScopedPtr<Image::ImageDecoder> decoder;
	if (ios) {
		if (!file.open("SplashScreen_Landscape_1136x640.png"))
			return;
		// App bundles may contain either Apple's optimized PNG or an unpacked standard PNG.
		file.seek(12);
		if (file.readUint32BE() == MKTAG('C', 'g', 'B', 'I'))
			decoder.reset(new Image::CgBIDecoder());
		else
			decoder.reset(new Image::PNGDecoder());
	} else {
		if (!file.open("Setup.bmp")) {
			// A target can also point directly at the installed Resource subdirectory.
			const Common::FSNode gamePath(ConfMan.getPath("path"));
			Common::FSDirectory parent(gamePath.getParent());
			if (!gamePath.getName().equalsIgnoreCase("Resource") || !file.open("Setup.bmp", parent))
				return;
		}
		decoder.reset(new Image::BitmapDecoder());
	}
	file.seek(0);
	if (!decoder->loadStream(file))
		return;
	const Graphics::Surface &image = *decoder->getSurface();
	if (image.w != (ios ? 1136 : 520) || image.h != (ios ? 640 : 428))
		return;
	const int w = MIN<int>(kRunawayScreenWidth, image.w * kRunawayViewportHeight / image.h);
	const int h = MIN<int>(kRunawayViewportHeight, image.h * kRunawayScreenWidth / image.w);
	_splash.create(w, h, _screen.format);
	_splash.blitFrom(image, Common::Rect(image.w, image.h), Common::Rect(w, h), &decoder->getPalette());
}

bool RunawayIntro::load(bool fullGame, byte chapter, Mode mode, Common::Language language, bool restoredContent) {
	_fullGame = fullGame;
	_chapter = chapter;
	_mode = mode;
	const bool titleMovie = language == Common::ES_ESP || language == Common::IT_ITA;
	const Graphics::PixelFormat format(2, 5, 6, 5, 0, 11, 5, 0, 0);
	_screen.create(kRunawayScreenWidth, kRunawayScreenHeight, format);
	if (chapter || mode == kOpeningOnly) {
		return _opening.load(chapter, titleMovie);
	}
	const bool ios = RunawayEngine::getIOSResources() != nullptr;
	if (fullGame && (ios || restoredContent))
		loadSplash(ios);
	// A01 is a publisher logo in these releases, but a story-opening title
	// in Spanish and Italian. German deliberately skips its copy.
	const bool publisherLogo = language == Common::FR_FRA ||
		(_fullGame && (language == Common::CS_CZE || language == Common::HU_HUN ||
			language == Common::NL_NLD || language == Common::PL_POL ||
			(language == Common::EN_ANY && RunawayVideo::usesGogLayout())));
	if (publisherLogo && !_publisher.load("DATAVA01.001"))
		return false;
	ChunkArchive archive;
	if (!archive.open(Common::Path("RESOURCE.A02")))
		return false;
	for (uint i = 0; i < ARRAYSIZE(_logo); ++i) {
		if (!_logo[i].load(archive, i, kLogoFrameCounts[i]))
			return false;
	}
	// Spanish, Italian and English CD display A02's fourth chunk before Pendulo.
	// German SE contains a leftover Tri Synergy card that it never loads.
	if (_fullGame && (titleMovie || (language == Common::EN_ANY && !publisherLogo)) && archive.chunkSize(3)) {
		if (!archive.readVariableChunk(3, _publisherCard) || !applyRunawayPatch(_publisherCard, _screen, kRunawayViewportTop))
			return false;
	}
	if (_mode == kLogoOnly) {
		return true;
	}
	if (_fullGame)
		return _opening.load(0, titleMovie);

	// 0x444390 displays X01 chunk 0 before entering scene 5030. The card
	// already contains the localized story text and the Runaway title.
	Common::Array<byte> pixels;
	if (!archive.open(Common::Path("RESOURCE.X01")) ||
			archive.chunkSize(0) != kRunawayScreenWidth * kRunawayViewportHeight * 2 ||
			!archive.readVariableChunk(0, pixels))
		return false;
	_story.create(kRunawayScreenWidth, kRunawayViewportHeight, format);
	for (int y = 0; y < _story.h; ++y) {
		uint16 *out = (uint16 *)_story.getBasePtr(0, y);
		for (int x = 0; x < _story.w; ++x)
			out[x] = READ_LE_UINT16(pixels.data() + (y * _story.w + x) * 2);
	}
	debugC(1, kDebugScene, "Runaway demo: Pendulo logo and story card loaded");
	return true;
}

void RunawayIntro::start(uint32 now) {
	if (_chapter || _mode == kOpeningOnly) {
		startStory(now);
	} else if (!_splash.empty()) {
		_phase = kSplash;
		_phaseStarted = now;
	} else {
		startPublisher(now);
	}
}

void RunawayIntro::startPublisher(uint32 now) {
	_splash.free();
	if (!_publisherCard.empty()) {
		_phase = kPublisherCard;
		_phaseStarted = now;
		update(now);
		return;
	}
	if (_publisher.frameCount()) {
		_phase = kPublisher;
		_phaseStarted = now;
		_audio.playIntroMusic(3);
		update(now);
		return;
	}
	startLogo(now);
}

void RunawayIntro::startLogo(uint32 now) {
	_phase = kLogo;
	_phaseStarted = now;
	_audio.playIntroMusic();
	update(now);
}

void RunawayIntro::startStory(uint32 now) {
	_audio.stopMusic();
	if (_mode == kLogoOnly) {
		_phase = kFinished;
		return;
	}
	if (_fullGame) {
		_phase = kOpening;
		_brightness = 255;
		_opening.start(now);
		return;
	}
	_phase = kStoryFadeIn;
	_phaseStarted = now;
	_brightness = 0;
}

void RunawayIntro::skip(uint32 now) {
	if (_phase == kSplash) {
		startPublisher(now);
		return;
	}
	if (_phase == kPublisherCard || _phase == kPublisher || _phase == kPublisherFade || _phase == kPublisherAudio) {
		_publisher.close();
		startLogo(now);
		return;
	}
	if (_phase == kOpening) {
		_opening.skip(now);
	}
	_audio.stopMusic();
	_phase = kFinished;
	_brightness = 0;
}

void RunawayIntro::skipSpeech(uint32 now) {
	if (_phase == kSplash) {
		startPublisher(now);
	} else if (_phase == kOpening) {
		_opening.skipSpeech(now);
	}
}

void RunawayIntro::update(uint32 now) {
	// Carry elapsed time across timed phases so delayed frames do not extend
	// the sequence. The engine clock stops while ScummVM dialogs pause audio.
	for (;;) {
		const uint32 elapsed = now - _phaseStarted;
		switch (_phase) {
		case kSplash:
			if (elapsed >= kLogoHoldDuration)
				startPublisher(now);
			return;
		case kPublisherCard: {
			const uint fadeStart = kPublisherCardFadeDuration + kPublisherCardHoldDuration;
			if (elapsed >= fadeStart + kPublisherCardFadeDuration) {
				startLogo(now);
			} else if (elapsed < kPublisherCardFadeDuration) {
				_brightness = 255 * elapsed / kPublisherCardFadeDuration;
			} else {
				_brightness = elapsed <= fadeStart ? 255 :
					255 * (kPublisherCardFadeDuration - (elapsed - fadeStart)) / kPublisherCardFadeDuration;
			}
			return;
		}
		case kPublisher: {
			// Only the French demo fades early; retail plays the entire movie.
			const uint lastFrame = _fullGame ? _publisher.frameCount() - 1 : MIN<uint>(90, _publisher.frameCount() - 1);
			const uint frame = MIN(_publisher.frameAtTime(elapsed), lastFrame);
			if (!_publisher.decodeToFrame(frame)) {
				_failed = true;
				_phase = kFinished;
				return;
			}
			_brightness = 255;
			if (frame == lastFrame) {
				_phase = _fullGame ? kPublisherAudio : kPublisherFade;
				_phaseStarted = now;
			}
			return;
		}
		case kPublisherFade:
			_brightness = 255 * (1000 - MIN<uint>(elapsed, 1000)) / 1000;
			if (elapsed >= 1000) {
				_phase = kPublisherAudio;
				_phaseStarted = now;
			}
			return;
		case kPublisherAudio:
			if (!_audio.musicPlaying() || elapsed >= 4000) {
				_publisher.close();
				startLogo(now);
			}
			return;
		case kLogo: {
			for (uint i = 0; i < ARRAYSIZE(_logo); ++i) {
				_logoFrames[i] = elapsed < kLogoTrackStarts[i] ? -1 :
					(int)MIN<uint32>((elapsed - kLogoTrackStarts[i]) / kLogoFrameDelays[i], kLogoFrameCounts[i] - 1);
			}
			const uint fadeStart = kLogoAnimationDuration + kLogoHoldDuration;
			if (elapsed >= fadeStart + kLogoFadeDuration) {
				_phase = kLogoAudio;
				continue;
			}
			_brightness = elapsed <= fadeStart ? 255 :
				255 * (kLogoFadeDuration - (elapsed - fadeStart)) / kLogoFadeDuration;
			return;
		}
		case kLogoAudio:
			_brightness = 0;
			if (_audio.musicPlaying())
				return;
			startStory(now);
			return;
		case kStoryFadeIn:
			if (elapsed >= kStoryFadeDuration) {
				_phase = kStory;
				_phaseStarted += kStoryFadeDuration;
				continue;
			}
			_brightness = 255 * elapsed / kStoryFadeDuration;
			return;
		case kStory:
			if (elapsed >= kStoryHoldDuration) {
				_phase = kStoryFadeOut;
				_phaseStarted += kStoryHoldDuration;
				_storyFadeDuration = kStoryFadeDuration;
				continue;
			}
			_brightness = 255;
			return;
		case kStoryFadeOut:
			if (elapsed >= _storyFadeDuration) {
				_phase = kFinished;
				continue;
			}
			_brightness = 255 * (_storyFadeDuration - elapsed) / _storyFadeDuration;
			return;
		case kOpening:
			_opening.update(now);
			if (_opening.finished())
				_phase = kFinished;
			return;
		case kFinished:
			_brightness = 0;
			return;
		}
	}
}

void RunawayIntro::draw() {
	if (_phase == kOpening) {
		_opening.draw(_screen);
		return;
	}
	_screen.fillRect(Common::Rect(_screen.w, _screen.h), 0);
	if (!_brightness)
		return;
	if (_phase == kSplash) {
		_screen.copyRectToSurface(_splash, (_screen.w - _splash.w) / 2, (_screen.h - _splash.h) / 2,
			Common::Rect(_splash.w, _splash.h));
	} else if (_phase == kPublisherCard) {
		applyRunawayPatch(_publisherCard, _screen, kRunawayViewportTop);
	} else if (_phase == kPublisher || _phase == kPublisherFade) {
		// The Czech DVD plays its 640x480 logo full screen.
		if (_publisher.width() == 640 && _publisher.height() == 480)
			_publisher.draw(_screen, Common::Rect(_screen.w, _screen.h));
		else
			_publisher.draw(_screen, Common::Rect(256, 234, 768, 534));
	} else if (_phase == kLogo) {
		for (uint i = 0; i < ARRAYSIZE(_logo); ++i) {
			if (_logoFrames[i] >= 0)
				_logo[i].draw(_screen, _logoFrames[i], 0, kRunawayViewportTop);
		}
	} else if (_phase == kStoryFadeIn || _phase == kStory || _phase == kStoryFadeOut) {
		_screen.blitFrom(_story, Common::Point(0, kRunawayViewportTop));
	}
	if (_brightness == 255)
		return;
	// Apply the original gamma fades to the RGB565 viewport without changing
	// backend gamma or affecting ScummVM's own dialogs.
	dimRunawayViewport(_screen, _brightness, 255);
}

} // End of namespace Hollywood

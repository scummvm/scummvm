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

#ifndef HOLLYWOOD_RUNAWAY_RUNAWAY1_PRESENTATION_H
#define HOLLYWOOD_RUNAWAY_RUNAWAY1_PRESENTATION_H

#include "common/random.h"
#include "common/language.h"
#include "common/ptr.h"
#include "common/str-enc.h"
#include "common/ustr.h"
#include "hollywood/runaway/runaway1/audio.h"
#include "hollywood/runaway/runaway1/graphics.h"
#include "hollywood/runaway/runaway1/ios.h"
#include "hollywood/runaway/runaway1/speech.h"
#include "hollywood/scene_text_store.h"

namespace Common {
struct Event;
}

namespace Hollywood {

void dimRunawaySurface(Graphics::Surface &surface, uint brightness, uint maximum);
void dimRunawayViewport(Graphics::ManagedSurface &screen, uint brightness, uint maximum = 1000);

// Shared input policy for full-screen sequences, including films hosted by rooms.
class RunawayPresentation {
public:
	virtual ~RunawayPresentation() {}
	// Returns true when the pause menu is requested.
	bool handlePresentationEvent(const Common::Event &event);
	void processPresentationInput(uint32 now);

	// The engine owns one mouse state across consecutive and nested presentations.
	class MouseState {
	public:
		~MouseState();
		Common::Point update(bool active);

	private:
		bool _active = false, _wasVisible = false;
	};

protected:
	virtual void skipPresentation(uint32 now) = 0;
	virtual void skipPresentationSpeech(uint32 now) {}
	virtual bool clickSkipsPresentation() const { return false; }

private:
	bool _skipRequested = false, _skipSpeechRequested = false;
};

class RunawayCredits {
public:
	static void drawRoll(Graphics::ManagedSurface &screen, const Graphics::ManagedSurface &roll, uint first);
	bool load(bool inMenu);
	void start(uint32 now, RunawayAudio &audio, bool restoredContent);
	void update(uint32 now, RunawayAudio &audio);
	bool finished() const;
	void draw(Graphics::ManagedSurface &screen);

private:
	bool _inMenu = false, _themePending = false, _themePlaying = false;
	Common::ScopedPtr<RunawayIOSCredits> _ios;
	Graphics::ManagedSurface _roll, _card;
	uint32 _started = 0, _now = 0;
};

class RunawayInterrogation {
public:
	RunawayInterrogation(Audio::Mixer *mixer, Common::CodePage codePage) :
		_audio(mixer), _codePage(codePage), _random("runawayInterrogation"), _speech(_audio, _random, RunawaySpeech::kRecordedLipSync) {}
	bool load();
	void start(uint32 now);
	void update(uint32 now);
	void skipSpeech();
	void stop();
	void draw(Graphics::ManagedSurface &screen) const;
	bool finished() const { return _phrase >= _phraseCount; }
	bool speaking() const { return _row != 0; }
	const Common::U32String &subtitle() const { return _speech.subtitle(); }
	byte subtitleColor() const { return _speech.subtitleColor(); }

private:
	void nextPhrase();
	void showSpeechRow();
	RunawayAudio _audio;
	Common::CodePage _codePage;
	Common::RandomSource _random;
	RunawaySpeech _speech;
	SceneTextStore _text;
	Graphics::ManagedSurface _background;
	RunawayAnimation _actors[3];
	uint _frames[3] = {};
	bool _idle[3] = {};
	byte _speakers[4] = {}, _phrase = 0, _phraseCount = 0;
	uint16 _row = 0, _lastRow = 0, _sample = 0;
	uint32 _now = 0, _lastTick[3] = {};
};

class RunawayEnding : public RunawayPresentation {
public:
	RunawayEnding(Audio::Mixer *mixer, Common::Language language) : _audio(mixer), _random("runawayEnding"), _language(language) {}
	bool load(bool museum = false);
	void start(uint32 now);
	void update(uint32 now);
	void skip(uint32 now);
	void draw(Graphics::ManagedSurface &screen) const;
	bool finished() const { return _stage == kFinished; }

private:
	void skipPresentation(uint32 now) override { skip(now); }
	bool clickSkipsPresentation() const override { return true; }

	enum Stage { kOutside, kSlideshow, kCard, kFinished };
	void nextSlide(uint32 now);
	RunawayAudio _audio;
	Common::RandomSource _random;
	Common::Language _language;
	bool _museum = false;
	Common::Array<Common::Path> _screenshots;
	Graphics::ManagedSurface _outside, _card, _slide, _demoLogo;
	RunawayAnimation _layers[7];
	Common::Array<byte> _occlusion[2];
	uint _frames[7] = {};
	bool _active[7] = {};
	Stage _stage = kOutside;
	uint _screenshot = 0;
	uint32 _started = 0, _now = 0, _lastTick = 0;
	uint32 _fadeStarted = 0, _fadeDuration = 0, _musicUntil = 0;
};

} // End of namespace Hollywood

#endif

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

#ifndef MM_MM2_VIEWS_PLAY_MODAL_H
#define MM_MM2_VIEWS_PLAY_MODAL_H

#include "common/func.h"
#include "common/ptr.h"
#include "common/system.h"
#include "graphics/views/events.h"
#include "mm/mm2/gfx/animation.h"
#include "mm/mm2/gfx/text_window.h"
#include "mm/mm2/sound_effect.h"

namespace MM {
namespace MM2 {

class ScriptServices;

namespace Views {

class EffectPlayback {
public:
	bool advance(uint32 now);

	uint32 deadline() const { return _ready ? _drainPoll : _noteEnd; }

	void start(const SoundEffectCursor &cursor, uint32 now);

private:
	SoundEffectCursor _cursor;
	SoundEffectNote _note;
	uint32 _noteEnd = 0, _drainPoll = 0;
	bool _playing = false, _ready = false;
};

class PlayInput : public Graphics::Views::UIElement {
protected:
	explicit PlayInput(const char *name) : UIElement(name) {}

	bool advanceEffect(uint32 now);

	template<class F>
	bool playEffect(int16 effect, const F &resume) {
		bool finished;
		if (!startEffect(effect, finished))
			return false;
		if (finished)
			return resume();

		struct Completion : Common::Functor0<bool> {
			F _resume;

			explicit Completion(const F &fn) : _resume(fn) {}

			bool isValid() const override { return true; }

			bool operator()() const override { return _resume(); }
		};
		_afterEffect.reset(new Completion(resume));
		return true;
	}

	virtual void inputReady() {}

	virtual void queueInput(const Common::Event &event);

public:
	uint32 effectDeadline() const { return _effect.deadline(); }

	bool effectPending() const { return static_cast<bool>(_afterEffect); }

	bool msgAction(const Graphics::Views::ActionMessage &msg) override;

	bool msgKeypress(const Graphics::Views::KeypressMessage &msg) override;

	virtual bool nextInputPoll(uint32 &deadline) const { return false; }

private:
	EffectPlayback _effect;
	Common::ScopedPtr<Common::Functor0<bool>> _afterEffect;

	bool startEffect(int16 effect, bool &finished);
};

class CommandDialog : public PlayInput {
protected:
	struct SceneKeyWait {
		Gfx::AnimationPlayback animation;
		uint32 nextPoll = 0;
		uint pollsLeft = 0;
		bool completed = false;

		bool poll(bool monster, uint16 &key, uint32 now, bool pollBacklog = false);

		void start(uint32 now);
	};

	explicit CommandDialog(const char *name) : PlayInput(name) {}

	void inputReady() override { tick(); }

	bool pollCursorKey(uint32 &nextPoll, uint16 &key) const;

	uint16 pollKey() const;

	void returnToPlay();

	ScriptServices &scripts() const;
};

class ServiceDialog : public CommandDialog {
public:
	bool isAnimating() const { return _input == kMonster && _scene.animation.isWaiting(); }

	bool msgFocus(const Graphics::Views::FocusMessage &msg) override final;

	bool nextInputPoll(uint32 &deadline) const override;

	bool tick() override;

private:
	enum Input { kNone, kRaw, kMonster, kIndoor, kCursor, kWindowCursor, kNumber, kTimer, kDelay, kChild };
	Input _input = kNone;
	SceneKeyWait _scene;
	uint32 _time = 0;
	uint32 _deadline = 0;
	uint32 _polls = 0;
	byte _column = 0, _row = 0;
	Gfx::TextWindowState *_numberWindow = nullptr;
	byte _digits[5] = {};
	byte _maxDigits = 0;
	uint _length = 0;
	bool _dispatching = false;
	bool _opening = false;
	bool _started = false;

	bool advance(uint32 now);

	void queueInput(const Common::Event &event) override;

protected:
	explicit ServiceDialog(const char *name) : CommandDialog(name) {}

	bool beginDialog();

	void drawNumberPrompt(const char *prompt);

	bool endDialog();

	virtual bool handleInput(uint16 key) = 0;

	template<class F>
	bool playSound(int16 effect, const F &resume) {
		const uint32 before = g_system->getMillis();
		return playEffect(effect, [this, before, resume]() {
			const uint32 now = g_system->getMillis();
			if (now != before)
				_time = now;
			return resume();
		});
	}

	void present();

	virtual bool startDialog() = 0;

	bool waitChild();

	bool waitCursor(byte column, byte row);

	bool waitIndoor();

	bool waitKey();

	bool waitKeyboard(uint16 count);

	bool waitMonster();

	bool waitNumber(Gfx::TextWindowState &window, byte maxDigits);

	bool waitTicks(uint16 ticks);

	bool waitWindowCursor();
};

} // namespace Views
} // namespace MM2
} // namespace MM

#endif

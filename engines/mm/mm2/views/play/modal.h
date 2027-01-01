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
#include "mm/mm2/metaengine.h"
#include "mm/mm2/sound_effect.h"

namespace MM {
namespace MM2 {

class ScriptServices;

namespace Views {

/**
 * Advances an effect across view ticks without blocking input dispatch.
 */
class EffectPlayback {
public:
	/**
	 * Advance playback at the supplied millisecond time. Return true at the end or on a key
	 * interruption; only combat consumes the interrupting key.
	 */
	bool advance(uint32 now);

	/**
	 * Return the next speaker check or note boundary in absolute milliseconds.
	 */
	uint32 deadline() const { return _ready ? _drainPoll : _noteEnd; }

	/**
	 * Begin playback at now in milliseconds using a copy of the effect cursor.
	 */
	void start(const SoundEffectCursor &cursor, uint32 now);

private:
	SoundEffectCursor _cursor; ///< Position in the effect's note sequence.
	SoundEffectNote _note;     ///< Tone currently playing or waiting for the speaker.
	uint32 _noteEnd = 0;       ///< Expected end of the tone in milliseconds.
	uint32 _drainPoll = 0;     ///< Next time in milliseconds to check whether the speaker is free.
	bool _playing = false;     ///< A tone has been queued and its interval has not finished.
	bool _ready = false;       ///< The next note was decoded but is waiting for the speaker.
};

/**
 * Shares keyboard dispatch and deferred sound completion between play and its dialogs.
 */
class PlayInput : public Graphics::Views::UIElement {
protected:
	/**
	 * Register the named input target in the view hierarchy.
	 */
	explicit PlayInput(const char *name) : UIElement(name) {}

	/**
	 * Advance a pending effect and return its continuation's result on completion. Waiting is not
	 * a failure.
	 */
	bool advanceEffect(uint32 now);

	/**
	 * Start an effect and run the continuation immediately if already finished, otherwise retain a
	 * copy until playback ends. Return false on startup or immediate continuation failure.
	 */
	template<class F>
	bool playEffect(int16 effect, const F &resume) {
		bool finished;
		if (!startEffect(effect, finished))
			return false;
		if (finished)
			return resume();

		/**
		 * Keep the continuation alive until playback finishes.
		 */
		struct Completion : Common::Functor0<bool> {
			F _resume; ///< Copy of the action to run after the last note.

			/**
			 * Keep the continuation alive across sound updates.
			 */
			explicit Completion(const F &fn) : _resume(fn) {}

			/**
			 * The callback is stored by value and needs no external binding.
			 */
			bool isValid() const override { return true; }

			/**
			 * Resume the dialog and propagate the continuation's success.
			 */
			bool operator()() const override { return _resume(); }
		};
		_afterEffect.reset(new Completion(resume));
		return true;
	}

	/**
	 * Notify the view that a buffered event is available. The default handler waits for the next tick.
	 */
	virtual void inputReady() {}

	/**
	 * Append the event to the shared play queue before notifying the receiving view.
	 */
	virtual void queueInput(const Common::Event &event);

public:
	/** Additional keymaps for the current input prompt. */
	virtual uint32 keymaps() const { return KBMODE_NONE; }

	/**
	 * Return the next wake-up time in milliseconds for the active sound effect.
	 */
	uint32 effectDeadline() const { return _effect.deadline(); }

	/**
	 * Return whether a continuation is waiting for an effect to finish.
	 */
	bool effectPending() const { return static_cast<bool>(_afterEffect); }

	/**
	 * Queue a mapped key when available, otherwise preserve the action code as an engine event.
	 */
	bool msgAction(const Graphics::Views::ActionMessage &msg) override;

	/**
	 * Queue the supplied key state as a key-down event and mark the message handled.
	 */
	bool msgKeypress(const Graphics::Views::KeypressMessage &msg) override;

	/**
	 * Supply an absolute deadline in milliseconds for polling between frames. Return false to use
	 * normal frame updates.
	 */
	virtual bool nextInputPoll(uint32 &deadline) const { return false; }

private:
	EffectPlayback _effect;                                 ///< Sound playback advanced between input events.
	Common::ScopedPtr<Common::Functor0<bool>> _afterEffect; ///< Owned continuation invoked once the effect finishes.

	/**
	 * Start the selected effect using the party's sound settings. On success, report in finished
	 * whether playback needs no further ticks.
	 */
	bool startEffect(int16 effect, bool &finished);
};

/**
 * Shares scene animation, cursor polling and return to play between command views.
 */
class CommandDialog : public PlayInput {
protected:
	/**
	 * Progress of a key wait that continues animating the scene.
	 */
	struct SceneKeyWait {
		Gfx::AnimationPlayback animation; ///< Animation to advance between polls.
		uint32 nextPoll = 0;              ///< Next polling deadline in milliseconds.
		uint pollsLeft = 0;               ///< Polls remaining in the current cycle.
		bool completed = false;           ///< The monster animation reached its end.

		/**
		 * Advance the monster or indoor scene through the polls due at now in milliseconds.
		 * A zero key means no input. With pollBacklog, check even the overdue polls.
		 */
		bool poll(bool monster, uint16 &key, uint32 now, bool pollBacklog = false);

		/**
		 * Reset the scene animation and make the first key poll due at now in milliseconds.
		 */
		void start(uint32 now);
	};

	/**
	 * Bind the named command dialog to the shared play input queue.
	 */
	explicit CommandDialog(const char *name) : PlayInput(name) {}

	/**
	 * Tick the dialog immediately after an input event is queued.
	 */
	void inputReady() override { tick(); }

	/**
	 * Poll the centered window at nextPoll, updating its cursor and deadline. A zero key means
	 * keep waiting; false indicates a window or clock update failed.
	 */
	bool pollCursorKey(uint32 &nextPoll, uint16 &key) const;

	/**
	 * Consume the next translated play key, or return zero when no key is available.
	 */
	uint16 pollKey() const;

	/**
	 * Close this dialog and tick the newly focused view, if any.
	 */
	void returnToPlay();

	/**
	 * Return the script and text services of the active play session.
	 */
	ScriptServices &scripts() const;
};

/**
 * Dispatches input and timed waits for a dialog until it returns to its caller.
 */
class ServiceDialog : public CommandDialog {
public:
	/**
	 * Return whether a monster prompt is waiting between animation frames.
	 */
	bool isAnimating() const { return _input == kMonster && _scene.animation.isWaiting(); }

	/**
	 * Start the dialog on initial focus only, preserving its state when a child closes.
	 */
	bool msgFocus(const Graphics::Views::FocusMessage &msg) override final;

	/**
	 * Supply the next scene or timed keyboard poll in milliseconds. Other waits use frame updates.
	 */
	bool nextInputPoll(uint32 &deadline) const override;

	/**
	 * Advance the focused dialog without recursive dispatch and tick the caller when control returns.
	 */
	bool tick() override;

private:
	/**
	 * Source of the next reply. Timers, animations and child views can complete without a key.
	 */
	enum Input {
		kNone,         ///< No reply is pending.
		kRaw,          ///< Read a key without animating the scene.
		kMonster,      ///< Poll while advancing the monster animation.
		kIndoor,       ///< Poll while advancing indoor sprites.
		kCursor,       ///< Animate a cursor at the requested screen position.
		kWindowCursor, ///< Poll at the cursor of the current text window.
		kNumber,       ///< Collect digits in the supplied text window.
		kTimer,        ///< Poll for a key at five-tick intervals until the timer expires.
		kDelay,        ///< Wait for the deadline without polling for a key.
		kChild         ///< Wait for the child view to return focus.
	};
	Input _input = kNone;                          ///< Wait mode controlling how the next answer is collected.
	SceneKeyWait _scene;                           ///< Animation and key polling progress during a scene wait.
	uint32 _time = 0;                              ///< Logical time of the current dialog step in milliseconds.
	uint32 _deadline = 0;                          ///< Next timer or cursor poll in milliseconds.
	uint32 _polls = 0;                             ///< Polls remaining during an interruptible delay.
	byte _column = 0;                              ///< Text column of the input cursor.
	byte _row = 0;                                 ///< Text row of the input cursor.
	Gfx::TextWindowState *_numberWindow = nullptr; ///< Borrowed text window used while entering a number.
	byte _digits[5] = {};                          ///< Digit characters already entered.
	byte _maxDigits = 0;                           ///< Input limit for the current numeric prompt.
	uint _length = 0;                              ///< Number of digits currently buffered.
	bool _dispatching = false;                     ///< Prevent recursive dispatch while processing an answer.
	bool _opening = false;                         ///< Initial focus must start the dialog rather than resume it.
	bool _started = false;                         ///< Result of startDialog() passed back to the caller.

	/**
	 * Process waits due by the given millisecond time and deliver completed input to the dialog.
	 * Return false on a failed operation or invalid wait state.
	 */
	bool advance(uint32 now);

	/**
	 * Advance overdue waits to just before the event time so the incoming key cannot satisfy an
	 * earlier poll.
	 */
	void queueInput(const Common::Event &event) override;

protected:
	/**
	 * Create a named command dialog with no pending input wait.
	 */
	explicit ServiceDialog(const char *name) : CommandDialog(name) {}

	/**
	 * Push the dialog and report whether it started. Close it on startup failure if it still has focus.
	 */
	bool beginDialog();

	/**
	 * Draw a centered prompt, restoring digits already entered during a numeric wait.
	 */
	void drawNumberPrompt(const char *prompt);

	/**
	 * Cancel the input wait and close the focused dialog, returning success to the dispatcher.
	 */
	bool endDialog();

	/**
	 * Process a completed wait as a key, numeric answer or zero for a timeout or child return.
	 * Return false to signal a service failure.
	 */
	virtual bool handleInput(uint16 key) = 0;

	/**
	 * Play an effect and update the dialog clock before resuming if playback took time. Propagate
	 * startup and immediate continuation failures.
	 */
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

	/**
	 * Request a redraw and draw the view stack immediately.
	 */
	void present();

	/**
	 * Initialize the first dialog phase on focus and report whether it started successfully.
	 */
	virtual bool startDialog() = 0;

	/**
	 * Resume with zero when the child view returns focus.
	 */
	bool waitChild();

	/**
	 * Wait for a key while animating the input cursor at the given text column and row.
	 */
	bool waitCursor(byte column, byte row);

	/**
	 * Wait for input while advancing the indoor scene.
	 */
	bool waitIndoor();

	/**
	 * Wait for a translated play key without animating a prompt.
	 */
	bool waitKey();

	/**
	 * Poll for a key up to twice count plus one times, five game ticks apart. Deliver zero on timeout.
	 */
	bool waitKeyboard(uint16 count);

	/**
	 * Poll for input until a key arrives or the monster animation completes.
	 */
	bool waitMonster();

	/**
	 * Start a fresh numeric entry of at most maxDigits digits. The caller must keep the window
	 * alive until input finishes.
	 */
	bool waitNumber(Gfx::TextWindowState &window, byte maxDigits);

	/**
	 * Delay for the specified game ticks without consuming queued keys.
	 */
	bool waitTicks(uint16 ticks);

	/**
	 * Wait for a key with an animated cursor at the current window position.
	 */
	bool waitWindowCursor();
};

} // namespace Views
} // namespace MM2
} // namespace MM

#endif

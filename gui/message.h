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

#ifndef MESSAGE_DIALOG_H
#define MESSAGE_DIALOG_H

#include "gui/dialog.h"
#include "common/str.h"
#include "common/str-array.h"

namespace Common {
template<class Res>
struct Functor0;
}

namespace GUI {

class CommandSender;
class StaticTextWidget;
class ButtonWidget;

enum {
	kMessageOK = 0,
	kMessageAlt = 1
};


/**
 * Simple message dialog ("alert box"): presents a text message in a dialog with up to two buttons.
 */
class MessageDialog : public Dialog {
public:
	MessageDialog(const Common::U32String &message);
	MessageDialog(const Common::String &message);
	MessageDialog(const Common::U32String &message,
				  const Common::U32String &defaultButton,
				  const Common::U32String &altButton = Common::U32String(),
				  Graphics::TextAlign alignment = Graphics::kTextAlignCenter,
				  const char *url = nullptr,
				  const Common::U32String &extraMessage = Common::U32String());
	MessageDialog(const Common::String &message,
				  const Common::String &defaultButton,
				  const Common::String &altButton = Common::String(),
				  Graphics::TextAlign alignment = Graphics::kTextAlignCenter,
				  const char *url = nullptr);
	MessageDialog(const Common::U32String &message,
				  const Common::U32String &defaultButton,
				  const Common::U32StringArray &altButtons,
				  Graphics::TextAlign alignment = Graphics::kTextAlignCenter);

	void handleCommand(CommandSender *sender, uint32 cmd, uint32 data) override;
	void reflowLayout() override;
	Common::U32String getSpokenDescription() const override;

private:
	const char *_url;
	void init(const Common::U32String &message,
			  const Common::U32String &defaultButton,
			  const Common::U32StringArray &altButtons,
			  Graphics::TextAlign alignment,
			  const char *url,
			  const Common::U32String &extraMessage);

protected:
	Common::U32String _message;
	Graphics::TextAlign _alignment;
	Common::Array<StaticTextWidget *> _lines;
	Common::Array<ButtonWidget *> _buttons;
	StaticTextWidget *_extraMessage;
};

/**
 * Timed message dialog: displays a message to the user for brief time period.
 */
class TimedMessageDialog : public MessageDialog {
public:
	TimedMessageDialog(const Common::U32String &message, uint32 duration);

	void handleTickle() override;

protected:
	uint32 _timer;
};

/**
 * Timed message dialog: displays a message with a countdown.
 */
class CountdownMessageDialog : public MessageDialog {
public:
	CountdownMessageDialog(const Common::U32String &message,
				  uint32 duration);
	CountdownMessageDialog(const Common::U32String &message,
				  uint32 duration,
				  const Common::U32String &defaultButton,
				  const Common::U32String &altButton = Common::U32String(),
				  Graphics::TextAlign alignment = Graphics::kTextAlignCenter,
				  const Common::U32String &countdownMessage = Common::U32String(""));

	void handleTickle() override;

protected:
	void updateCountdown();

	uint32 _timer;
	uint32 _startTime;
	Common::U32String _countdownMessage;
};

/**
 * Message dialog with button to open a specified URL
 */
class MessageDialogWithURL : public MessageDialog {
public:
	MessageDialogWithURL(const Common::U32String &message, const char *url);
	MessageDialogWithURL(const Common::String &message, const char *url);
	MessageDialogWithURL(const Common::U32String &message, const char *url, const Common::U32String &defaultButton, Graphics::TextAlign alignment = Graphics::kTextAlignCenter);
	MessageDialogWithURL(const Common::String &message, const char *url, const char *defaultButton, Graphics::TextAlign alignment = Graphics::kTextAlignCenter);
};

/**
 * Display a progress message until MIDI device detection finishes.
 *
 * @remarks
 * Some MIDI backends takes long time when scanning the MIDI devices for first time.
 * e.g., Windows MIDI Services on Windows 11 25H2 or later.
 *
 * Those backends will try to warm-up the MIDI backend to avoid this issue,
 * but the player may request any MIDI APIs before the warm-up is finished.
 * If it happens, the UI thread may be blocked, inducing OS to mark the process as unresponsive.
 *
 * In that case, this dialog would be spawned to:
 * - Let player know the reason what is happening: MIDI device scan is taking a lot of time.
 * - Keep UI events processed to prevent process marked as unresponsive.
 */
class MidiDeviceScanDialog : public MessageDialog {
public:
	/**
	 * Show a modal progress dialog while the MIDI backend warm-up is pending and the GUI is active.
	 * Return immediately if @p isComplete already reports completion.
	 * Call this function on the UI thread.
	 *
	 * @param isComplete Predicate returning true once MIDI backend warm-up finishes.
	 *                   Polled on the UI thread and must return promptly without blocking.
	 * @return True if completion was observed, false if the GUI is inactive or the dialog
	 *         closed before completion.
	 */
	static bool waitForCompletion(const Common::Functor0<bool> &isComplete);

	/**
	 * Process a dialog tick.
	 * Close the dialog when the completion predicate returns true.
	 */
	void handleTickle() override;

	/**
	 * Ignore Escape key to prevent dismissing the dialog while warm-up is running.
	 * Forward other keys to @ref GUI::Dialog::handleKeyDown.
	 *
	 * @param state The pressed key and its modifier flags.
	 */
	void handleKeyDown(Common::KeyState state) override;

protected:
	/**
	 * Construct a progress dialog with a completion predicate.
	 *
	 * @param isComplete Predicate returning true once MIDI backend warm-up finishes.
	 *                   Polled on the UI thread and must return promptly without blocking.
	 */
	explicit MidiDeviceScanDialog(const Common::Functor0<bool> &isComplete);

	/** This predicate must be valid for the dialog's lifetime. */
	const Common::Functor0<bool> &_isComplete;

private:
	/** Modal results for the warm-up wait. */
	enum Result {
		kInterrupted = 0,
		kCompleted = 1
	};
};

} // End of namespace GUI

#endif

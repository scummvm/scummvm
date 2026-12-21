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

#ifndef NGI_ANIGAMES_UI_MESSAGEDIALOG_H
#define NGI_ANIGAMES_UI_MESSAGEDIALOG_H

#include "ngi/adv/anigames/model/events.h"
#include "ngi/adv/anigames/ui/box.h"
#include "ngi/adv/anigames/ui/dialog.h"

namespace NGI {

namespace AniGames {

struct Picture;

// Message_replaceTag (43EB40), Text_replacePlaceholders (415500): the first <tag> of every kind
// in the text becomes the value that the event carries
Common::String replaceMessageTags(const Event &event, const Common::String &text);

// An adviser with a question or a report (MessageDialog_ctor 43D680, singleton 482F4C)
class MessageDialog : public Dialog {
public:
	explicit MessageDialog(const Event &event);
	~MessageDialog() override;

	// the test of 43E0B0: Office_getAdviser, slot 2 of the adviser (Adviser_getMode), one at rest
	// does not speak
	static bool adviserActive(int adviser);
	// the getter of 43E240 and Screen_show
	static void show(const Event &event);
	static MessageDialog *instance() { return _instance; }

	// MessageDialog_draw (43DAB0)
	void paint() override;
	// MessageDialog_layout (43D950)
	void createButtons() override;
	// the code at 43DA90
	void onClose() override;
	// MessageDialog_answerYes (43DE00), MessageDialog_answerNo (43DE20)
	void onAccepted() override;
	void onCanceled() override;

	TextBox *box() const { return _box; }

private:
	// MessageDialog_setText (43DC30)
	void setText();

	Event _event;
	const EventInfo *_info;
	Picture *_header;
	Picture *_side;
	Picture *_portrait;
	int _portraitHeight = 59;
	int _portraitTop = 20;
	int _frame = -1;
	TextBox *_box = nullptr;

	static MessageDialog *_instance;
};

// The panda that speaks while a sound plays (MessageDialog2_ctor 43E3E0, singleton 482F50)
class MessageDialog2 : public Dialog {
public:
	explicit MessageDialog2(const Event &event);
	~MessageDialog2() override;

	// the getter of 43E2C0 and Screen_show
	static void show(const Event &event);
	static MessageDialog2 *instance() { return _instance; }

	// MessageDialog2_play (43E7D0): the two pictures change while the sound plays
	void tick() override;
	// MessageDialog2_hasSound (43E750): the picture of the frame
	void paint() override;
	// MessageDialog2_open (43E6E0)
	void createButtons() override;
	// MessageDialog2_close (43E710)
	void onClose() override;
	// MessageDialog2_setSound (43E7C0): a click closes the dialog
	bool onLeftDown(const MouseEvent &event) override;
	bool onRightDown(const MouseEvent &event) override;

private:
	Picture *_pictures[2];
	int _frame = 0;
	uint64 _stamp = 0;
	int _sound = 0;

	static MessageDialog2 *_instance;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif

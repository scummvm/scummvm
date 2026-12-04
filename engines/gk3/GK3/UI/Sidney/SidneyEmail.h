/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, version 3 of the License.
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

/*
 * Based on G-Engine (https://github.com/kromenak/gengine),
 * Copyright (C) Clark Kromenaker and the G-Engine contributors.
 */

// UI for the email subscreen in Sidney.
//
#ifndef GK3_GK3_UI_SIDNEY_SIDNEYEMAIL_H
#define GK3_GK3_UI_SIDNEY_SIDNEYEMAIL_H

#include "common/str.h"
#include "common/array.h"

#include "gk3/GK3/UI/Sidney/Components/SidneyMenuBar.h"
#include "gk3/Engine/Util/StringUtil.h"

namespace GK3 {

class Actor;
class PersistState;
class SidneyButton;
class UILabel;
class UINineSlice;
class UIScrollRect;

class SidneyEmail {
public:
	void Init(Actor *parent, Actor *newEmailParent);

	void Show();
	void Hide();

	void CheckNewEmail();
	void UpdateNewEmail(float deltaTime);

	void OnPersist(PersistState &ps);

private:
	// Root of this subscreen.
	Actor *mRoot = nullptr;

	// The menu bar.
	SidneyMenuBar mMenuBar;

	// The window containing the email list.
	Actor *mEmailListWindow = nullptr;

	// In the email list, labels that have been created to show received emails.
	Common::Array<UILabel *> mEmailListItems;

	// The window containing the single email view.
	Actor *mEmailWindow = nullptr;

	// Label to populate with single email data.
	UILabel *mFromLabel = nullptr;
	UILabel *mToLabel = nullptr;
	UILabel *mCCLabel = nullptr;
	UILabel *mDateLabel = nullptr;
	UILabel *mSubjectLabel = nullptr;

	// The email body is contained inside this scroll rect.
	UIScrollRect *mBodyScrollRect = nullptr;

	// The body of most emails is made up of labels.
	Common::Array<UILabel *> mBodyLabels;
	int mUsedBodyLabelCount = 0;

	// One email body uses some boxes...
	Common::Array<UINineSlice *> mBodyBoxes;

	// And another email contains some images.
	Common::Array<UIImage *> mBodyImages;

	// Buttons for actions on an email.
	SidneyButton *mNextButton = nullptr;
	SidneyButton *mPrevButton = nullptr;

	// Represents one email that can be received.
	struct Email {
		// Typical email fields.
		Common::String from;
		Common::String to;
		Common::String cc;
		Common::String date;
		Common::String subject;
		Common::Array<Common::String> body;

		// A score and flag that are set when viewing this email.
		Common::String scoreEvent;
		Common::String flag;
	};

	// Contains all emails that can be received and that are known by the game.
	// Key is the email ID specified in SIDNEYEMAIL.TXT.
	string_map_ci<Email> mAllEmails;

	// IDs of emails that have been received, in order received.
	Common::Array<Common::String> mReceivedEmails;

	// Keeps track of which emails we have read.
	string_set_ci mReadEmails;

	// For forward/back support, the index of the email we are looking at.
	int mCurrentEmailIndex = -1;

	// New email label.
	UILabel *mNewEmailLabel = nullptr;

	// If true, play "New Email" SFX on next update.
	// Doing this avoids issue where this SFX won't play when you use Action Skip.
	bool mPlayNewEmailSfx = false;

	// Controls "new email" label blink behavior.
	const float kNewEmailBlinkInterval = 0.5f;
	float mNewEmailBlinkTimer = -1.0f;

	void ReceiveEmail(const Common::String &emailId);

	void ShowEmailList();
	void ViewEmail(const Common::String &emailId, int emailIndex);
	void BuildEmailBody(const Common::String &emailId);
	UILabel *GetBodyLabel(const Common::String &text);

	void OnNextEmailButtonPressed();
	void OnPrevEmailButtonPressed();
	void OnReplyButtonPressed();
	void OnComposeButtonPressed();
	void OnPrintButtonPressed();
	void OnCloseButtonPressed();
};

} // namespace GK3

#endif

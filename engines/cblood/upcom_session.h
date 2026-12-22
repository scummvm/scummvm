/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 */

#ifndef CBLOOD_UPCOM_SESSION_H
#define CBLOOD_UPCOM_SESSION_H

#include "cblood/upcom_script.h"

namespace Common {
class Serializer;
}

namespace CBlood {

struct UpcomSession {
	byte context[UpcomScript::kContextBytes] = {};
	byte saved[UpcomScript::kSavedBytes] = {};
	byte text[2 * UpcomScript::kTextBytes] = {};
	byte workspace[UpcomScript::kWorkspaceBytes] = {};
	uint16 cursor = 0;

	void synchronize(Common::Serializer &s);

	void selectScript(uint32 scriptOffset, uint32 companionOffset) {
		WRITE_BE_UINT32(context + UpcomScript::kScriptStart, Dialogue::kBaseAddress + scriptOffset);
		WRITE_BE_UINT32(context + UpcomScript::kMaskStart, Dialogue::kBaseAddress + companionOffset);
	}

	void clearText() {
		WRITE_BE_UINT16(context + UpcomScript::kPanelMode, 0);
		memset(text, 0, sizeof(text));
	}

	int16 panelMode() const {
		return READ_BE_INT16(context + UpcomScript::kPanelMode);
	}

	bool ending() const { return panelMode() < 0; }
	bool awaitingResume() const { return panelMode() > 0; }
	bool composing() const { return panelMode() == 0; }
	bool hasInput() const { return READ_BE_UINT32(text) != 0; }

	uint16 cursorSlot() const {
		return cursor < UpcomScript::kRowSlots ? cursor : UpcomScript::kRowSlots - 1;
	}

	byte *reply() { return text + UpcomScript::kTextBytes; }
	byte *compactReply() { return workspace + UpcomScript::kSentenceBytes; }

	bool process(UpcomScript::Operation operation, const UpcomScript::Environment &env,
			const UpcomScript::Dictionary &dictionary, UpcomScript::ScanOutcome &outcome, uint32 initialPayload = 0);
};

} // namespace CBlood

#endif

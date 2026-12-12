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

namespace CBlood {

struct UpcomSession {
	byte context[30] = {}, saved[16] = {}, text[32] = {}, workspace[64] = {};
	uint16 cursor = 0;

	void selectScript(uint32 scriptOffset, uint32 companionOffset) {
		WRITE_BE_UINT32(context, 0x61400 + scriptOffset);
		WRITE_BE_UINT32(context + 4, 0x61400 + companionOffset);
	}

	void clearText() {
		WRITE_BE_UINT16(context + 28, 0);
		memset(text, 0, sizeof(text));
	}

	bool submit(byte *dialogue, uint32 dialogueSize, const byte *icons,
			const byte *planets, uint32 planetsSize, byte *screen, uint32 screenSize,
			uint16 elapsedClock, uint16 shownClock, UpcomScript::RandomSource randomSource,
			void *randomContext, bool resume, uint32 payloadReg, UpcomScript::ScanOutcome &outcome) {
		UpcomScript::ExpansionResult expansion = {};
		return UpcomScript::runSentence(dialogue, dialogueSize, context, saved, text, sizeof(text), cursor,
			workspace, sizeof(workspace), icons + 0x7e, icons, planets, planetsSize, screen, screenSize,
			elapsedClock, shownClock, randomSource, randomContext, resume, payloadReg, outcome, expansion);
	}
};

} // namespace CBlood
#endif

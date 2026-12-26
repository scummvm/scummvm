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
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include "cblood/upcom_session.h"
#include "common/serializer.h"

namespace CBlood {

void UpcomSession::synchronize(Common::Serializer &s) {
	s.syncBytes(context, sizeof(context));
	s.syncBytes(saved, sizeof(saved));
	s.syncBytes(text, sizeof(text));
	s.syncBytes(workspace, sizeof(workspace));
	s.syncAsUint16BE(cursor);
}

bool UpcomSession::process(UpcomScript::Operation operation, const UpcomScript::Environment &env,
		const UpcomScript::Dictionary &dictionary, UpcomScript::ScanOutcome &outcome, uint32 initialPayload) {
	using namespace UpcomScript;

	if (operation == kStartSentence) {
		NormalizeResult normalized;
		if (!normalizeSentence(text, sizeof(text), cursor, dictionary.input, workspace, sizeof(workspace), normalized))
			return false;
	}

	if (!scan(env, *this, operation, initialPayload, outcome))
		return false;

	if (outcome == kScanCleanup) {
		compactReply()[0] = 0;
		WRITE_BE_UINT16(context + kRetries, kRetryLimit);
		memset(text, 0, kRowSlots);
	}

	ExpansionResult expanded;
	return expandReply(compactReply(), kSentenceBytes, dictionary.reply, dictionary.planets,
			dictionary.planetsSize, env.shownClock, reply(), kTextBytes, expanded);
}

} // namespace CBlood

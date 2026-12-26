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

#include "cblood/input.h"
#include "cblood/upcom_presenter.h"

namespace CBlood {
namespace UpcomPresenter {

Action advance(State &state, Context &context) {
	for (;;) {
		switch (state.phase) {
		case State::kStart:
			context.buttons = (context.buttons & 0x00ff) | 0x0300;
			context.handFlags |= kHandLocked;
			state.phase = State::kHandAck;
			break;
		case State::kHandAck:
			if (context.handFlags != kHandFixed)
				return kWait;

			if (context.replyVisual != context.idleVisual)
				context.visualPc = context.replyVisual;

			state.timerData = context.voiceRate < 32 ? 50 : context.voiceRate;
			state.phase = State::kReplyRow;
			break;
		case State::kReplyRow:
			if (context.drawPending)
				return kWait;

			state.slot = 0;
			state.phase = State::kSlot;
			return kDrawReply;
		case State::kSlot:
			if (state.slot == 8) {
				state.phase = State::kFinalSpeech;
				break;
			}

			state.token = context.replyWords[state.slot];

			if (state.token <= 1) {
				state.phase = State::kGlyph;
				break;
			}

			if (context.speechPlaying)
				return kWait;

			context.handFlags |= kHandLocked;
			state.phase = State::kStartSpeech;
			return kRunVisual;
		case State::kStartSpeech:
			state.phase = State::kGlyph;

			return kSpeak;
		case State::kGlyph:
			if (context.drawPending)
				return kWait;

			state.phase = State::kSlot;
			return kRevealGlyph;
		case State::kFinalSpeech:
			if (context.speechPlaying)
				return kWait;

			state.phase = State::kRelease;
			return kRunVisual;
		case State::kRelease:
			if (context.replyVisual != context.idleVisual)
				context.visualPc = context.idleVisual;

			context.handFlags &= ~kHandLocked;
			state.releaseCounter = context.counter;
			state.phase = State::kWaitCounter;
			break;
		case State::kWaitCounter:
			if (context.counter == state.releaseCounter)
				return kWait;

			context.buttons = 0;
			state.phase = State::kComplete;
			return kDone;
		case State::kComplete:
			return kDone;
		}
	}
}

} // namespace UpcomPresenter
} // namespace CBlood

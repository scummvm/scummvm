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

#ifndef CBLOOD_UPCOM_SCRIPT_H
#define CBLOOD_UPCOM_SCRIPT_H

#include "cblood/upcom_data.h"

namespace CBlood {

struct UpcomSession;

namespace UpcomScript {

struct AssignmentResult {
	uint32 next;
	byte recordClass;
	byte payloadBytes;
	bool stopped;
};

struct ConditionResult {
	uint32 next;
	byte recordClass;
	byte payloadBytes;
	bool zeroFlag;
};

struct MatchResult {
	uint32 next;
	uint32 group;
	uint32 bitIndex;
	bool randomUsed;
};

struct EmitResult {
	uint32 afterPayload;
	uint32 group;
	uint32 bitIndex;
	uint32 replyLength;
};

struct ExpansionResult {
	uint32 inputBytes;
	uint32 outputBytes;
};

struct NormalizeResult {
	uint32 inputBytes;
	uint32 outputBytes;
};

enum ScanOutcome {
	kScanReply,
	kScanCleanup
};

enum Effect {
	kToggleRandom,
	kSetOption
};

enum Operation {
	kStartSentence,
	kResumeReply
};

enum ContextField {
	kScriptStart = 0,
	kMaskStart = 4,
	kMatchedRecord = 8,
	kMatchedGroup = 12,
	kMatchedLength = 16,
	kMatchedBit = 18,
	kMatchFlags = 20,
	kConditionFlags = 21,
	kCandidateFlags = 22,
	kReplyCount = 24,
	kRetries = 26,
	kPanelMode = 28,
	kContextBytes = 30
};

enum {
	kSavedBytes = 16,
	kRowSlots = 8,
	kTextBytes = 2 * kRowSlots,
	kSentenceBytes = 32,
	kWorkspaceBytes = 2 * kSentenceBytes,
	kRetryLimit = 7
};

typedef uint32 (*RandomSource)(void *context);

struct Environment {
	byte *resource;
	uint32 size;
	uint16 elapsedClock;
	uint16 shownClock;
	RandomSource nextRandom;
	void *randomContext;
	void (*notify)(void *, Effect);
	void *listener;

	void signal(Effect effect) const {
		if (notify)
			notify(listener, effect);
	}
};

struct Dictionary {
	const byte *input;
	const byte *reply;
	const byte *planets;
	uint32 planetsSize;
};

bool normalizeSentence(byte *input, uint32 inputSize, uint16 &cursor, const byte *mapping, byte *output,
		uint32 outputSize, NormalizeResult &result);

bool expandReply(const byte *compact, uint32 compactSize, const byte *mapping, const byte *planets,
		uint32 planetsSize, uint16 shownClock, byte *output, uint32 outputSize, ExpansionResult &result);

bool emitReply(byte *resource, uint32 size, uint32 record, uint32 group, uint32 bitIndex, byte *reply,
		uint32 replySize, EmitResult &result);

bool matchSentence(const byte *resource, uint32 size, uint32 record, uint32 group, uint32 bitIndex,
		const byte *input, uint32 inputSize, uint32 randomValue, byte &matchFlags, byte &candidateFlags,
		MatchResult &result);

bool testConditions(const byte *script, uint32 size, uint32 record, const byte *bits, uint32 bitsSize,
		uint16 elapsedClock, byte &matchFlags, byte &conditionFlags, ConditionResult &result);

bool applyAssignments(byte *resource, uint32 size, uint32 record, byte &conditionFlags, byte &panelMode,
		AssignmentResult &result);

bool scan(const Environment &env, UpcomSession &session, Operation operation, uint32 initialPayload,
		ScanOutcome &outcome);

} // namespace UpcomScript

} // namespace CBlood

#endif

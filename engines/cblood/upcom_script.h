#ifndef CBLOOD_UPCOM_SCRIPT_H
#define CBLOOD_UPCOM_SCRIPT_H

#include "common/scummsys.h"
#include "common/endian.h"

namespace CBlood {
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

inline bool consumeNumber(byte *input, uint32 size, uint32 &pos, uint16 &parserWord, uint16 &value) {
	value = 0;
	for (;;) {
		if (pos >= size) return false;
		parserWord = uint16(((parserWord & 0xff00) | input[pos]) - 0x70);
		if (int16(parserWord) < 0) return true;
		input[pos++] = 0;
		value = uint16(uint(value) * 10 + parserWord);
	}
}

inline bool normalizeSentence(byte *input, uint32 inputSize, uint16 &cursor, const byte *mapping,
		byte *output, uint32 outputSize, NormalizeResult &result) {
	cursor = 0;
	uint32 in = 0, out = 0;
	for (;;) {
		if (in >= inputSize || out >= outputSize) return false;
		const byte token = input[in++];
		if (!token) {
			output[out] = 0;
			result = {in, out};
			return true;
		}
		const byte mapped = mapping[token];
		output[out++] = mapped;
		if (mapped > 3) continue;
		uint16 parserWord = token, value = 0;
		if (!consumeNumber(input, inputSize, in, parserWord, value)) return false;
		if (mapped == 3) {
			if (out >= outputSize) return false;
			output[out++] = byte(value);
			if (out >= outputSize) return false;
			byte second = 0;
			if (output[out] == 0x6f) {
				++out;
				if (!consumeNumber(input, inputSize, in, parserWord, value)) return false;
				second = byte(value);
			}
			if (out >= outputSize) return false;
			output[out++] = second;
		} else {
			if (outputSize - out < 2) return false;
			output[out++] = byte(value >> 8);
			output[out++] = byte(value);
		}
	}
}

inline bool appendDigits(uint16 value, byte *output, uint32 outputSize, uint32 &written) {
	uint divisor = 10000;
	bool started = false;
	while (divisor) {
		const uint digit = value / divisor;
		value %= divisor;
		if (digit || started || divisor == 1) {
			if (written >= outputSize) return false;
			output[written++] = byte(0x70 + digit);
			started = true;
		}
		divisor /= 10;
	}
	return true;
}

inline bool expandReply(const byte *compact, uint32 compactSize, const byte *mapping,
		const byte *planets, uint32 planetsSize, uint16 shownClock,
		byte *output, uint32 outputSize, ExpansionResult &result) {
	if (outputSize < 16) return false;
	for (uint i = 0; i < 16; ++i) output[i] = 0;
	uint32 in = 0, written = 0;
	for (;;) {
		if (in >= compactSize) return false;
		const byte id = compact[in++];
		if (!id) {
			result = {in, written};
			return true;
		}
		if (written >= outputSize) return false;
		output[written++] = mapping[id];
		if (id > 3) continue;
		if (compactSize - in < 2) return false;
		const byte first = compact[in++], second = compact[in++];
		if (id == 1) {
			const uint16 value = uint16((uint16(first) << 8) | second);
			if (!appendDigits(value ? value : uint16(shownClock / 100), output, outputSize, written)) return false;
		} else if (id == 3) {
			const uint index = first ? first - 1 : second ? second - 1 : 0;
			const uint offset = index * 4 + (first ? 2 : 0);
			if (offset >= planetsSize || planetsSize - offset < 2) return false;
			if (!appendDigits(planets[offset + 1], output, outputSize, written) || written >= outputSize) return false;
			output[written++] = 0x6f;
			if (!appendDigits(planets[offset] & 0x7f, output, outputSize, written)) return false;
		}
	}
}

inline void advanceMask(uint32 &group, uint32 &bitIndex) {
	if (uint16(bitIndex) == 0) {
		bitIndex = 7;
		group += 3;
	} else {
		--bitIndex;
	}
}

inline bool advanceSentence(const byte *resource, uint32 pos, uint32 end, uint32 &group, uint32 &bitIndex) {
	while (pos < end) {
		const uint tokenLength = resource[pos] < 4 ? 3 : 1;
		if (tokenLength > end - pos) return false;
		advanceMask(group, bitIndex);
		pos += tokenLength;
	}
	return true;
}

inline bool emitReply(byte *resource, uint32 size, uint32 record, uint32 group,
		uint32 bitIndex, byte *reply, uint32 replySize, EmitResult &result) {
	if (record >= size || size - record < 2) return false;
	const uint length = resource[record] & 0x1f;
	if (!length || length > size - record - 2) return false;
	const uint32 end = record + 2 + length;
	resource[record + 1] |= 0x80;
	uint32 written = 0;
	for (uint32 pos = record + 2; pos < end;) {
		const uint tokenLength = resource[pos] < 4 ? 3 : 1;
		if (tokenLength > end - pos || group >= size || size - group < 2) return false;
		if (!(resource[group + 1] & (1U << (bitIndex & 7)))) {
			if (written >= replySize || tokenLength > replySize - written - 1) return false;
			for (uint i = 0; i < tokenLength; ++i) reply[written++] = resource[pos + i];
		}
		advanceMask(group, bitIndex);
		pos += tokenLength;
	}
	if (written >= replySize) return false;
	reply[written] = 0;
	result = {end, group, bitIndex, written};
	return true;
}

inline bool matchSentence(const byte *resource, uint32 size, uint32 record,
		uint32 group, uint32 bitIndex, const byte *input, uint32 inputSize,
		uint32 randomValue, byte &matchFlags, byte &candidateFlags, MatchResult &result) {
	if (record >= size || size - record < 2) return false;
	const uint length = resource[record] & 0x1f;
	if (!length || length > size - record - 2) return false;
	const uint32 end = record + 2 + length;
	const byte flags = resource[record + 1];
	candidateFlags = flags;
	bool rejected = (flags & 0x81) == 0x80;
	const bool randomUsed = !rejected && (flags & 8);
	if (randomUsed && ((randomValue >> 8) & 0xffff) > 0x8000) rejected = true;
	if (!rejected && (flags & 4)) {
		uint32 pos = record + 2, in = 0;
		while (pos < end && !rejected) {
			const uint tokenLength = resource[pos] < 4 ? 3 : 1;
			if (tokenLength > end - pos || in > inputSize || tokenLength > inputSize - in) return false;
			for (uint n = 0; n < tokenLength; ++n)
				if (resource[pos + n] != input[in + n]) rejected = true;
			pos += tokenLength;
			in += tokenLength;
		}
		if (!rejected) {
			if (in >= inputSize) return false;
			rejected = input[in] != 0;
		}
		if (!rejected) matchFlags |= 0x80;
	} else if (!rejected && (flags & 2)) {
		matchFlags |= 0x80;
	} else if (!rejected) {
		uint32 pos = record + 2, testGroup = group, testBit = uint16(bitIndex);
		while (pos < end && !rejected) {
			const uint tokenLength = resource[pos] < 4 ? 3 : 1;
			if (tokenLength > end - pos || testGroup >= size || size - testGroup < 3) return false;
			matchFlags &= 0xfe;
			const byte mask = byte(1U << (testBit & 7));
			if (!(resource[testGroup + 2] & mask)) {
				bool found = false;
				for (uint32 in = 0;;) {
					if (in >= inputSize) return false;
					if (!input[in]) break;
					const uint inputLength = input[in] < 4 ? 3 : 1;
					if (inputLength > inputSize - in) return false;
					bool equal = inputLength == tokenLength;
					for (uint n = 0; equal && n < tokenLength; ++n)
						equal = resource[pos + n] == input[in + n];
					found |= equal;
					in += inputLength;
				}
				if (found) matchFlags |= 0x81;
				const bool tokenMatched = (matchFlags & 1) != 0;
				matchFlags &= 0xfe;
				if (!tokenMatched && (resource[testGroup] & mask)) rejected = true;
			}
			advanceMask(testGroup, testBit);
			pos += tokenLength;
		}
	}
	if (rejected) matchFlags &= 0x7f;
	if (!advanceSentence(resource, record + 2, end, group, bitIndex)) return false;
	result = {end, group, bitIndex, randomUsed};
	return true;
}

inline bool testConditions(const byte *script, uint32 size, uint32 record,
		const byte *bits, uint32 bitsSize, uint16 elapsedClock,
		byte &matchFlags, byte &conditionFlags, ConditionResult &result) {
	bool failed = false;
	for (;;) {
		if (record >= size || size - record < 2) return false;
		const byte header = script[record];
		const byte kind = header & 0xe0;
		const uint length = header & 0x1f;
		if (!(kind & 0x80) || header == 0xff || length < 2 || (length & 1) || length > size - record - 2)
			return false;
		if (!failed) {
			uint pos = 0;
			if (kind != 0x80) {
				const uint16 threshold = READ_BE_UINT16(script + record + 2);
				const uint16 elapsed = elapsedClock / 100;
				failed = kind == 0xa0 ? elapsed < threshold : elapsed >= threshold;
				pos = 2;
			}
			for (; pos < length && !failed; pos += 2) {
				const int16 predicate = int16(READ_BE_UINT16(script + record + 2 + pos));
				const uint bit = predicate < 0 ? uint(-int(predicate)) : uint(predicate);
				if (bit / 8 >= bitsSize) return false;
				const bool set = (bits[bit / 8] & (1U << (bit & 7))) != 0;
				failed = predicate < 0 ? set : !set;
			}
			if (failed) conditionFlags |= 0x80;
		}
		matchFlags |= script[record + 1];
		record += 2 + length;
		if (record >= size) return false;
		const byte next = script[record];
		if (next == 0xff || !(next & 0x80)) {
			result = {record, byte(next & 0xe0), byte(next & 0x1f), next == 0xff || !(next & 0xe0)};
			return true;
		}
	}
}

inline bool applyAssignments(byte *resource, uint32 size, uint32 record,
		byte &conditionFlags, byte &panelMode, AssignmentResult &result) {
	const uint32 stateOffset = 0x1730;
	for (;;) {
		if (record >= size) return false;
		const byte header = resource[record];
		const byte kind = header & 0xe0;
		const byte length = header & 0x1f;
		if (kind != 0x40) {
			result = {record, kind, length, false};
			return true;
		}
		if (size - record < 2) return false;
		if (length > size - record - 2 || (length & 1)) return false;
		const byte previousFlags = resource[record + 1];
		resource[record + 1] |= 0x80;
		if ((previousFlags & 0x81) != 0x81) {
			if (!length) {
				conditionFlags |= 0x80;
				panelMode |= 0x80;
				result = {record, 0, 0, true};
				return true;
			}
			for (uint32 pos = record + 2; pos < record + 2 + length; pos += 2) {
				const int16 value = int16(READ_BE_UINT16(resource + pos));
				const uint bit = value < 0 ? uint(-int(value)) : uint(value);
				const uint32 address = stateOffset + bit / 8;
				if (address >= size) return false;
				const byte mask = byte(1U << (bit & 7));
				if (value < 0) resource[address] &= ~mask;
				else resource[address] |= mask;
			}
		}
		record += 2 + length;
	}
}

enum ScanOutcome { kScanReply, kScanCleanup };
typedef uint32 (*RandomSource)(void *context);

inline bool skipSentence(const byte *resource, uint32 size, uint32 &record, uint32 &group, uint32 &bitIndex) {
	if (record >= size || size - record < 2) return false;
	const uint length = resource[record] & 0x1f;
	if (!length || length > size - record - 2) return false;
	const uint32 end = record + 2 + length;
	if (!advanceSentence(resource, record + 2, end, group, bitIndex)) return false;
	record = end;
	return true;
}

inline bool scan(byte *resource, uint32 size, byte *context, byte *saved,
		const byte *input, uint32 inputSize, byte *reply, uint32 replySize,
		byte *screen, uint32 screenSize, uint16 elapsedClock,
		RandomSource randomSource, void *randomContext, bool fresh, uint32 initialPayloadReg, ScanOutcome &outcome) {
	const uint32 base = 0x61400, state = 0x1730;
	if (size < state + 0x100 || screenSize < 24504 || !randomSource) return false;
	uint32 bitIndex = 0, payloadReg = initialPayloadReg, group = 0, record = 0;
	if (!fresh) {
		bitIndex = READ_BE_UINT32(saved); payloadReg = READ_BE_UINT32(saved + 4);
		const uint32 groupAddress = READ_BE_UINT32(saved + 8), recordAddress = READ_BE_UINT32(saved + 12);
		if (groupAddress < base || recordAddress < base) return false;
		group = groupAddress - base; record = recordAddress - base;
		if (record >= size || group > size) return false;
	}
	for (;;) {
		if (fresh) {
			const uint32 scriptAddress = READ_BE_UINT32(context), groupAddress = READ_BE_UINT32(context + 4);
			if (scriptAddress < base || groupAddress < base) return false;
			record = scriptAddress - base; group = groupAddress - base; bitIndex = 7;
			if (record >= size || group >= size) return false;
			if (uint16(randomSource(randomContext)) < 0x800) { resource[state + 1] ^= 2; screen[24502] ^= 1; }
			if (uint16(randomSource(randomContext)) >= 0xe800) { resource[state] |= 0x80; screen[23862] |= 1; }
			context[20] = context[21] = 0; WRITE_BE_UINT16(context + 24, 0); WRITE_BE_UINT16(context + 18, 7);
			AssignmentResult initial = {};
			if (!applyAssignments(resource, size, record, context[21], context[28], initial)) return false;
			record = initial.next; payloadReg &= 0xffff0000; fresh = false;
		}
		context[20] = context[21] = 0;
		if (record >= size) return false;
		byte header = resource[record], kind = header & 0xe0;
		payloadReg = (payloadReg & 0xffff0000) | (header & 0x1f);
		bool retry = header == 0xff;
		if (!retry && (kind & 0x80)) {
			for (;;) {
				context[20] = context[21] = 0;
				ConditionResult condition = {};
				if (!testConditions(resource, size, record, resource + state, size - state, elapsedClock,
					context[20], context[21], condition)) return false;
				record = condition.next; payloadReg &= 0xffff0000;
				if (!(context[21] & 0x80)) break;
				if (context[20] & 0x80) { retry = true; break; }
				for (;;) {
					if (record >= size) return false;
					header = resource[record]; kind = header & 0xe0;
					payloadReg = (payloadReg & 0xffff0000) | (header & 0x1f);
					if (header == 0xff) { retry = true; break; }
					if (!kind) {
						if (!skipSentence(resource, size, record, group, bitIndex)) return false;
						continue;
					}
					if ((kind & 0x80) && (!(context[20] & 0x40) || (record + 1 < size && (resource[record + 1] & 0x20)))) break;
					const uint length = header & 0x1f;
					if (size - record < 2 || length > size - record - 2) return false;
					record += 2 + length; payloadReg &= 0xffff0000;
				}
				if (retry) break;
			}
			if (!retry) {
				AssignmentResult assigned = {};
				if (!applyAssignments(resource, size, record, context[21], context[28], assigned)) return false;
				record = assigned.next; payloadReg &= 0xffff0000;
				if (assigned.stopped) { outcome = kScanCleanup; return true; }
				continue;
			}
		} else if (!retry && kind == 0x40) {
			const uint length = header & 0x1f;
			if (size - record < 2 || length > size - record - 2) return false;
			record += 2 + length;
			continue;
		} else if (!retry) {
			if (size - record < 2) return false;
			const uint32 matchedRecord = record, matchedGroup = group;
			const uint16 matchedBit = uint16(bitIndex);
			WRITE_BE_UINT32(context + 8, base + record); WRITE_BE_UINT32(context + 12, base + group);
			WRITE_BE_UINT16(context + 16, header & 0x1f); WRITE_BE_UINT16(context + 18, matchedBit);
			const byte flags = resource[record + 1];
			const uint32 chance = ((flags & 0x81) != 0x80 && (flags & 8)) ? randomSource(randomContext) : 0;
			MatchResult matched = {};
			if (!matchSentence(resource, size, record, group, bitIndex, input, inputSize, chance,
				context[20], context[22], matched)) return false;
			record = matched.next; group = matched.group; bitIndex = matched.bitIndex;
			if (context[20] & 0x80) {
				AssignmentResult assigned = {};
				if (!applyAssignments(resource, size, record, context[21], context[28], assigned)) return false;
				record = assigned.next; payloadReg = (payloadReg & 0xffff0000) | assigned.payloadBytes;
				WRITE_BE_UINT32(saved, bitIndex); WRITE_BE_UINT32(saved + 4, payloadReg);
				WRITE_BE_UINT32(saved + 8, base + group); WRITE_BE_UINT32(saved + 12, base + record);
				EmitResult emitted = {};
				if (!emitReply(resource, size, matchedRecord, matchedGroup, (bitIndex & 0xffff0000) | matchedBit,
					reply, replySize, emitted)) return false;
				group = emitted.group; bitIndex = emitted.bitIndex;
				if (reply[0]) {
					WRITE_BE_UINT16(context + 24, uint16(READ_BE_UINT16(context + 24) + 1));
					context[28] |= 1; outcome = kScanReply; return true;
				}
			}
			continue;
		}
		if (retry) {
			const uint16 remaining = uint16(READ_BE_UINT16(context + 26) - 1);
			WRITE_BE_UINT16(context + 26, remaining);
			if (int16(remaining) < 0 || READ_BE_UINT16(context + 24)) {
				context[28] &= 0xfe; outcome = kScanCleanup; return true;
			}
			fresh = true;
		}
	}
}

inline bool runSentence(byte *resource, uint32 resourceSize, byte *context, byte *saved,
		byte *entered, uint32 enteredSize, uint16 &cursor, byte *workspace, uint32 workspaceSize,
		const byte *inputMap, const byte *replyMap, const byte *planets, uint32 planetsSize,
		byte *screen, uint32 screenSize, uint16 elapsedClock, uint16 shownClock,
		RandomSource randomSource, void *randomContext, bool resume, uint32 payloadReg,
		ScanOutcome &outcome, ExpansionResult &expansion) {
	if (enteredSize < 32 || workspaceSize < 64) return false;
	if (!resume) {
		NormalizeResult normalized = {};
		if (!normalizeSentence(entered, enteredSize, cursor, inputMap, workspace, workspaceSize, normalized)) return false;
	}
	if (!scan(resource, resourceSize, context, saved, workspace, workspaceSize,
		workspace + 32, workspaceSize - 32, screen, screenSize, elapsedClock,
		randomSource, randomContext, !resume, payloadReg, outcome)) return false;
	if (outcome == kScanCleanup) {
		workspace[32] = 0;
		WRITE_BE_UINT16(context + 26, 7);
		for (uint i = 0; i < 8; ++i) entered[i] = 0;
	}
	return expandReply(workspace + 32, workspaceSize - 32, replyMap, planets, planetsSize,
		shownClock, entered + 16, enteredSize - 16, expansion);
}

} // namespace UpcomScript
} // namespace CBlood

#endif

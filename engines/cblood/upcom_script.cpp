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

namespace CBlood {
namespace UpcomScript {

using namespace Dialogue;

enum {
	kDigitZero = 0x70,
	kCoordSeparator = 0x6f,
	kNumberToken = 1,
	kCoordinateToken = 3,
	kClockMinute = 100,
	kFirstMaskBit = 7,
	kChanceThreshold = 0x8000,
	kToggleThreshold = 0x0800,
	kOptionThreshold = 0xe800
};

enum MaskPlane {
	kRequired,
	kOmitFromReply,
	kIgnoreInInput,
	kMaskPlanes
};

enum SentenceFlag {
	kRepeat = 1,
	kUnconditional = 2,
	kExact = 4,
	kChance = 8
};

enum AssignmentFlag {
	kAssignOnce = 1
};

enum MatchFlag {
	kWordFound = 1,
	kAccepted = 0x80
};

enum ConditionFlag {
	kNextGroup = 0x20,
	kSkipGroup = 0x40,
	kRetryOnFailure = 0x80
};

enum {
	kFailed = 0x80,
	kStop = 0x80,
	kReplyPending = 1
};

static bool alreadySpoken(byte flags) {
	return (flags & (kVisited | kRepeat)) == kVisited;
}

static bool consumeNumber(byte *input, uint32 size, uint32 &pos, uint16 &parserWord, uint16 &value) {
	value = 0;

	for (;;) {
		if (pos >= size)
			return false;

		parserWord = (uint16)(((parserWord & 0xff00) | input[pos]) - kDigitZero);

		if ((int16)parserWord < 0)
			return true;

		input[pos++] = 0;
		value = (uint16)((uint)value * 10 + parserWord);
	}
}

bool normalizeSentence(byte *input, uint32 inputSize, uint16 &cursor, const byte *mapping, byte *output,
		uint32 outputSize, NormalizeResult &result) {
	cursor = 0;
	uint32 in = 0, out = 0;

	for (;;) {
		if (in >= inputSize || out >= outputSize)
			return false;

		const byte token = input[in++];

		if (!token) {
			output[out] = 0;
			result = {in, out};
			return true;
		}

		const byte mapped = mapping[token];
		output[out++] = mapped;

		if (mapped >= kFirstWord)
			continue;

		uint16 parserWord = token, value = 0;

		if (!consumeNumber(input, inputSize, in, parserWord, value))
			return false;

		if (mapped == kCoordinateToken) {
			if (out >= outputSize)
				return false;

			output[out++] = (byte)value;

			if (out >= outputSize)
				return false;

			byte second = 0;

			if (output[out] == kCoordSeparator) {
				++out;
				if (!consumeNumber(input, inputSize, in, parserWord, value))
					return false;

				second = (byte)value;
			}

			if (out >= outputSize)
				return false;

			output[out++] = second;
		} else {
			if (outputSize - out < 2)
				return false;

			output[out++] = (byte)(value >> 8);
			output[out++] = (byte)value;
		}
	}
}

static bool appendDigits(uint16 value, byte *output, uint32 outputSize, uint32 &written) {
	uint divisor = 10000;
	bool started = false;

	while (divisor) {
		const uint digit = value / divisor;
		value %= divisor;

		if (digit || started || divisor == 1) {
			if (written >= outputSize)
				return false;

			output[written++] = (byte)(kDigitZero + digit);
			started = true;
		}

		divisor /= 10;
	}

	return true;
}

bool expandReply(const byte *compact, uint32 compactSize, const byte *mapping, const byte *planets,
		uint32 planetsSize, uint16 shownClock, byte *output, uint32 outputSize, ExpansionResult &result) {
	if (outputSize < kTextBytes)
		return false;

	for (uint i = 0; i < kTextBytes; ++i)
		output[i] = 0;

	uint32 in = 0, written = 0;

	for (;;) {
		if (in >= compactSize)
			return false;

		const byte id = compact[in++];

		if (!id) {
			result = {in, written};
			return true;
		}

		if (written >= outputSize)
			return false;

		output[written++] = mapping[id];

		if (id >= kFirstWord)
			continue;

		if (compactSize - in < 2)
			return false;

		const byte first = compact[in++], second = compact[in++];

		if (id == kNumberToken) {
			const uint16 value = (uint16)(((uint16)first << 8) | second);
			if (!appendDigits(value ? value : (uint16)(shownClock / kClockMinute), output, outputSize, written))
				return false;
		} else if (id == kCoordinateToken) {
			const uint index = first ? first - 1 : second ? second - 1 : 0;
			const uint offset = index * Alien::kRecordSize + (first ? Alien::kTarget : 0);

			if (offset >= planetsSize || planetsSize - offset < 2)
				return false;

			const PlanetLocation location(READ_BE_UINT16(planets + offset));
			if (!appendDigits(location.x(), output, outputSize, written) || written >= outputSize)
				return false;

			output[written++] = kCoordSeparator;

			if (!appendDigits(location.y(), output, outputSize, written))
				return false;
		}
	}
}

static void advanceMask(uint32 &group, uint32 &bitIndex) {
	if ((uint16)bitIndex == 0) {
		bitIndex = kFirstMaskBit;
		group += kMaskPlanes;
	} else {
		--bitIndex;
	}
}

static bool advanceSentence(const byte *resource, uint32 pos, uint32 end, uint32 &group, uint32 &bitIndex) {
	while (pos < end) {
		const uint bytes = tokenLength(resource[pos]);
		if (bytes > end - pos)
			return false;

		advanceMask(group, bitIndex);
		pos += bytes;
	}

	return true;
}

bool emitReply(byte *resource, uint32 size, uint32 record, uint32 group, uint32 bitIndex, byte *reply,
		uint32 replySize, EmitResult &result) {
	if (record >= size || size - record < kRecordHeader)
		return false;

	const Record row(resource[record]);
	if (!row.length || !row.fits(record, size))
		return false;

	const uint32 end = row.next(record);
	resource[record + 1] |= kVisited;
	uint32 written = 0;

	for (uint32 pos = record + kRecordHeader; pos < end;) {
		const uint bytes = tokenLength(resource[pos]);
		if (bytes > end - pos || group >= size || size - group < 2)
			return false;

		if (!(resource[group + kOmitFromReply] & (1U << (bitIndex & 7)))) {
			if (written >= replySize || bytes > replySize - written - 1)
				return false;

			for (uint i = 0; i < bytes; ++i)
				reply[written++] = resource[pos + i];
		}

		advanceMask(group, bitIndex);
		pos += bytes;
	}

	if (written >= replySize)
		return false;

	reply[written] = 0;
	result = {end, group, bitIndex, written};
	return true;
}

static bool findWord(const byte *word, uint bytes, const byte *input, uint32 size, bool &found) {
	found = false;
	for (uint32 pos = 0; pos < size;) {
		if (!input[pos])
			return true;

		const uint length = tokenLength(input[pos]);
		if (length > size - pos)
			return false;

		if (length == bytes && !memcmp(word, input + pos, bytes))
			found = true;

		pos += length;
	}

	return false;
}

static bool matchExact(const byte *words, uint32 length, const byte *input, uint32 size, bool &rejected) {
	for (uint32 pos = 0; pos < length;) {
		const uint bytes = tokenLength(words[pos]);
		if (bytes > length - pos || pos > size || bytes > size - pos)
			return false;

		if (memcmp(words + pos, input + pos, bytes)) {
			rejected = true;
			return true;
		}

		pos += bytes;
	}

	if (length >= size)
		return false;

	rejected = input[length] != 0;
	return true;
}

bool matchSentence(const byte *resource, uint32 size, uint32 record, uint32 group, uint32 bitIndex,
		const byte *input, uint32 inputSize, uint32 randomValue, byte &matchFlags, byte &candidateFlags,
		MatchResult &result) {
	if (record >= size || size - record < kRecordHeader)
		return false;

	const Record row(resource[record]);
	if (!row.length || !row.fits(record, size))
		return false;

	const uint32 end = row.next(record);
	const byte flags = resource[record + 1];
	candidateFlags = flags;
	bool rejected = alreadySpoken(flags);
	const bool randomUsed = !rejected && (flags & kChance);

	if (randomUsed && ((randomValue >> 8) & 0xffff) > kChanceThreshold)
		rejected = true;

	if (!rejected && (flags & kExact)) {
		const uint32 start = record + kRecordHeader;
		if (!matchExact(resource + start, end - start, input, inputSize, rejected))
			return false;

		if (!rejected)
			matchFlags |= kAccepted;
	} else if (!rejected && (flags & kUnconditional)) {
		matchFlags |= kAccepted;
	} else if (!rejected) {
		uint32 pos = record + kRecordHeader, testGroup = group, testBit = (uint16)bitIndex;

		while (pos < end && !rejected) {
			const uint bytes = tokenLength(resource[pos]);
			if (bytes > end - pos || testGroup >= size || size - testGroup < kMaskPlanes)
				return false;

			matchFlags &= ~kWordFound;
			const byte mask = (byte)(1U << (testBit & 7));

			if (!(resource[testGroup + kIgnoreInInput] & mask)) {
				bool found;
				if (!findWord(resource + pos, bytes, input, inputSize, found))
					return false;

				if (found)
					matchFlags |= kAccepted;
				else if (resource[testGroup + kRequired] & mask)
					rejected = true;
			}

			advanceMask(testGroup, testBit);
			pos += bytes;
		}
	}

	if (rejected)
		matchFlags &= ~kAccepted;

	if (!advanceSentence(resource, record + kRecordHeader, end, group, bitIndex))
		return false;

	result = {end, group, bitIndex, randomUsed};
	return true;
}

bool testConditions(const byte *script, uint32 size, uint32 record, const byte *bits, uint32 bitsSize,
		uint16 elapsedClock, byte &matchFlags, byte &conditionFlags, ConditionResult &result) {
	bool failed = false;

	for (;;) {
		if (record >= size || size - record < kRecordHeader)
			return false;

		const byte header = script[record];
		const Record row(header);
		const uint length = row.length;

		if (!(row.kind & kCondition) || header == kEnd || length < kOperandSize ||
				(length & 1) || !row.fits(record, size))
			return false;

		if (!failed) {
			uint pos = 0;
			if (row.kind != kCondition) {
				const uint16 threshold = READ_BE_UINT16(script + record + kRecordHeader);
				const uint16 elapsed = elapsedClock / kClockMinute;
				failed = row.kind == kTimeAtLeast ? elapsed < threshold : elapsed >= threshold;
				pos = 2;
			}

			for (; pos < length && !failed; pos += 2) {
				const int16 predicate = READ_BE_INT16(script + record + kRecordHeader + pos);
				const uint bit = predicate < 0 ? (uint)(-(int)predicate) : (uint)predicate;

				if (bit / 8 >= bitsSize)
					return false;

				const bool set = (bits[bit / 8] & (1U << (bit & 7))) != 0;
				failed = predicate < 0 ? set : !set;
			}

			if (failed)
				conditionFlags |= kFailed;
		}

		matchFlags |= script[record + 1];
		record = row.next(record);

		if (record >= size)
			return false;

		const byte next = script[record];

		if (next == kEnd || !(next & kCondition)) {
			result = {record, (byte)(next & kKindMask), (byte)(next & kLengthMask),
					next == kEnd || !(next & kKindMask)};
			return true;
		}
	}
}

bool applyAssignments(byte *resource, uint32 size, uint32 record, byte &conditionFlags, byte &panelMode,
		AssignmentResult &result) {
	Flags flags = Flags::fromResource(resource, size);

	for (;;) {
		if (record >= size)
			return false;

		const Record row(resource[record]);
		if (row.kind != kAssignment) {
			result = {record, row.kind, row.length, false};
			return true;
		}

		if (!row.fits(record, size) || (row.length & 1))
			return false;

		const byte previousFlags = resource[record + 1];
		resource[record + 1] |= kVisited;

		if ((previousFlags & (kVisited | kAssignOnce)) != (kVisited | kAssignOnce)) {
			if (!row.length) {
				conditionFlags |= kFailed;
				panelMode |= kStop;
				result = {record, 0, 0, true};

				return true;
			}

			for (uint32 pos = record + kRecordHeader; pos < row.next(record); pos += 2) {
				const int16 value = READ_BE_INT16(resource + pos);
				const uint bit = value < 0 ? (uint)(-(int)value) : (uint)value;
				if (!flags.assign(bit, value >= 0))
					return false;
			}
		}

		record = row.next(record);
	}
}

static bool skipSentence(const byte *resource, uint32 size, uint32 &record, uint32 &group, uint32 &bitIndex) {
	if (record >= size || size - record < kRecordHeader)
		return false;

	const Record row(resource[record]);
	if (!row.length || !row.fits(record, size))
		return false;

	const uint32 end = row.next(record);

	if (!advanceSentence(resource, record + kRecordHeader, end, group, bitIndex))
		return false;

	record = end;
	return true;
}

enum SavedField {
	kSavedBit = 0,
	kSavedPayload = 4,
	kSavedGroup = 8,
	kSavedRecord = 12
};

class Scanner {
public:
	Scanner(const Environment &env, UpcomSession &session)
		: _env(env),
		  _session(session),
		  _context(session.context),
		  _flags(Flags::fromResource(env.resource, env.size)) {}

	bool run(Operation operation, uint32 initialPayload, ScanOutcome &outcome);

private:
	enum Step {
		kContinue,
		kReply,
		kCleanup,
		kRetry,
		kInvalid
	};

	bool beginSentence();
	bool restorePosition();
	void savePosition(byte payloadBytes);
	Step processRecord();
	Step processCondition();
	Step skipRejected();
	Step processSentence(const Record &row);
	Step retry();

	const Environment &_env;
	UpcomSession &_session;
	byte *_context;
	Flags _flags;
	uint32 _record = 0;
	uint32 _group = 0;
	uint32 _bit = 0;
	uint32 _payload = 0;
};

bool Scanner::beginSentence() {
	const uint32 script = READ_BE_UINT32(_context + kScriptStart);
	const uint32 masks = READ_BE_UINT32(_context + kMaskStart);
	if (script < kBaseAddress || masks < kBaseAddress)
		return false;

	_record = script - kBaseAddress;
	_group = masks - kBaseAddress;
	_bit = kFirstMaskBit;

	if (_record >= _env.size || _group >= _env.size)
		return false;

	if ((uint16)_env.nextRandom(_env.randomContext) < kToggleThreshold) {
		_flags.toggle(kRandomBranch);
		_env.signal(kToggleRandom);
	}

	if ((uint16)_env.nextRandom(_env.randomContext) >= kOptionThreshold) {
		_flags.assign(kOptionalBranch, true);
		_env.signal(kSetOption);
	}

	_context[kMatchFlags] = 0;
	_context[kConditionFlags] = 0;
	WRITE_BE_UINT16(_context + kReplyCount, 0);
	WRITE_BE_UINT16(_context + kMatchedBit, kFirstMaskBit);

	AssignmentResult initial;
	if (!applyAssignments(_env.resource, _env.size, _record, _context[kConditionFlags], _context[kPanelMode], initial))
		return false;

	_record = initial.next;
	return true;
}

bool Scanner::restorePosition() {
	_bit = READ_BE_UINT32(_session.saved + kSavedBit);
	_payload = READ_BE_UINT32(_session.saved + kSavedPayload);
	const uint32 group = READ_BE_UINT32(_session.saved + kSavedGroup);
	const uint32 record = READ_BE_UINT32(_session.saved + kSavedRecord);
	if (group < kBaseAddress || record < kBaseAddress)
		return false;

	_group = group - kBaseAddress;
	_record = record - kBaseAddress;

	return _record < _env.size && _group <= _env.size;
}

void Scanner::savePosition(byte payloadBytes) {
	WRITE_BE_UINT32(_session.saved + kSavedBit, _bit);
	WRITE_BE_UINT32(_session.saved + kSavedPayload, (_payload & 0xffff0000) | payloadBytes);
	WRITE_BE_UINT32(_session.saved + kSavedGroup, kBaseAddress + _group);
	WRITE_BE_UINT32(_session.saved + kSavedRecord, kBaseAddress + _record);
}

Scanner::Step Scanner::skipRejected() {
	const bool skipGroup = (_context[kMatchFlags] & kSkipGroup) != 0;

	while (_record < _env.size) {
		const byte header = _env.resource[_record];
		if (header == kEnd)
			return kRetry;

		const Record row(header);
		if (!row.fits(_record, _env.size))
			return kInvalid;

		if (row.kind == kSentence) {
			if (!skipSentence(_env.resource, _env.size, _record, _group, _bit))
				return kInvalid;
			continue;
		}

		if ((row.kind & kCondition) && (!skipGroup || (_env.resource[_record + 1] & kNextGroup)))
			return kContinue;

		_record = row.next(_record);
	}

	return kInvalid;
}

Scanner::Step Scanner::processCondition() {
	ConditionResult condition;
	if (!testConditions(_env.resource, _env.size, _record, _flags.data(), _flags.size(), _env.elapsedClock,
				_context[kMatchFlags], _context[kConditionFlags], condition))
		return kInvalid;

	_record = condition.next;
	if (_context[kConditionFlags] & kFailed) {
		if (_context[kMatchFlags] & kRetryOnFailure)
			return kRetry;

		return skipRejected();
	}

	AssignmentResult assigned;
	if (!applyAssignments(_env.resource, _env.size, _record, _context[kConditionFlags], _context[kPanelMode], assigned))
		return kInvalid;

	_record = assigned.next;
	return assigned.stopped ? kCleanup : kContinue;
}

Scanner::Step Scanner::processSentence(const Record &row) {
	const uint32 start = _record;
	const uint32 group = _group;
	const uint16 bit = (uint16)_bit;

	WRITE_BE_UINT32(_context + kMatchedRecord, kBaseAddress + start);
	WRITE_BE_UINT32(_context + kMatchedGroup, kBaseAddress + group);
	WRITE_BE_UINT16(_context + kMatchedLength, row.length);
	WRITE_BE_UINT16(_context + kMatchedBit, bit);

	const byte flags = _env.resource[start + 1];
	const uint32 chance = !alreadySpoken(flags) && (flags & kChance) ? _env.nextRandom(_env.randomContext) : 0;
	MatchResult match;
	if (!matchSentence(_env.resource, _env.size, start, group, _bit, _session.workspace,
				sizeof(_session.workspace), chance, _context[kMatchFlags], _context[kCandidateFlags], match))
		return kInvalid;

	_record = match.next;
	_group = match.group;
	_bit = match.bitIndex;
	if (!(_context[kMatchFlags] & kAccepted))
		return kContinue;

	AssignmentResult assigned;
	if (!applyAssignments(_env.resource, _env.size, _record, _context[kConditionFlags], _context[kPanelMode], assigned))
		return kInvalid;

	_record = assigned.next;
	savePosition(assigned.payloadBytes);

	EmitResult emitted;
	if (!emitReply(_env.resource, _env.size, start, group, (_bit & 0xffff0000) | bit,
				_session.compactReply(), kSentenceBytes, emitted))
		return kInvalid;

	_group = emitted.group;
	_bit = emitted.bitIndex;
	if (!_session.compactReply()[0])
		return kContinue;

	const uint16 count = READ_BE_UINT16(_context + kReplyCount);
	WRITE_BE_UINT16(_context + kReplyCount, (uint16)(count + 1));
	_context[kPanelMode] |= kReplyPending;
	return kReply;
}

Scanner::Step Scanner::processRecord() {
	_context[kMatchFlags] = 0;
	_context[kConditionFlags] = 0;

	if (_record >= _env.size)
		return kInvalid;

	const byte header = _env.resource[_record];
	if (header == kEnd)
		return kRetry;

	const Record row(header);
	if (row.kind & kCondition)
		return processCondition();

	if (_env.size - _record < kRecordHeader)
		return kInvalid;

	if (row.kind != kAssignment)
		return processSentence(row);

	if (!row.fits(_record, _env.size))
		return kInvalid;

	_record = row.next(_record);
	return kContinue;
}

Scanner::Step Scanner::retry() {
	const uint16 remaining = (uint16)(READ_BE_UINT16(_context + kRetries) - 1);
	WRITE_BE_UINT16(_context + kRetries, remaining);

	if ((int16)remaining < 0 || READ_BE_UINT16(_context + kReplyCount)) {
		_context[kPanelMode] &= ~kReplyPending;
		return kCleanup;
	}

	return beginSentence() ? kContinue : kInvalid;
}

bool Scanner::run(Operation operation, uint32 initialPayload, ScanOutcome &outcome) {
	if (!_flags.hasBytes(kPackedBytes) || !_env.nextRandom)
		return false;

	_payload = initialPayload;
	const bool ready = operation == kStartSentence ? beginSentence() : restorePosition();
	if (!ready)
		return false;

	for (;;) {
		Step step = processRecord();
		if (step == kRetry)
			step = retry();

		if (step == kContinue)
			continue;

		if (step == kInvalid)
			return false;

		outcome = step == kReply ? kScanReply : kScanCleanup;
		return true;
	}
}

bool scan(const Environment &env, UpcomSession &session, Operation operation, uint32 initialPayload,
		ScanOutcome &outcome) {
	return Scanner(env, session).run(operation, initialPayload, outcome);
}

} // namespace UpcomScript
} // namespace CBlood

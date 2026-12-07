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

#include "common/endian.h"
#include "common/system.h"
#include "common/textconsole.h"

#include "audio/audiostream.h"
#include "audio/decoders/raw.h"

#include "bolt/bolt.h"
#include "bolt/carnival/cdi_audio.h"
#include "bolt/carnival/cdi_display.h"

namespace Bolt {

static const int16 kFilterCoefficients[4][2] = {
	{ 0x000, 0x000 },
	{ 0x0F0, 0x000 },
	{ 0x1CC, -0x0D0 },
	{ 0x188, -0x0DC }
};

static const byte kHeaderOffsets[8] = { 4, 5, 6, 7, 12, 13, 14, 15 };
static const byte kDataOffsets[8] = { 16, 16, 17, 17, 18, 18, 19, 19 };

static const byte kAttenuationGains[45] = {
	0xFF, 0xE4, 0xCB, 0xB5, 0xA2, 0x90, 0x80, 0x72,
	0x66, 0x5B, 0x51, 0x48, 0x40, 0x39, 0x33, 0x2E,
	0x29, 0x24, 0x20, 0x1D, 0x1A, 0x17, 0x14, 0x12,
	0x10, 0x0E, 0x0D, 0x0B, 0x0A, 0x09, 0x08, 0x07,
	0x06, 0x06, 0x05, 0x05, 0x04, 0x04, 0x03, 0x03,
	0x03, 0x02, 0x02, 0x02, 0x02
};

static const byte kLevelTable[16] = {
	0x00, 0x10, 0x00, 0x11, 0x00, 0x00, 0x00, 0x01, 0x00, 0x04, 0x00, 0x05, 0x00, 0x00, 0x00, 0x01
};

CdiAudio::CdiAudio(Audio::Mixer *mixer) {
	int32 i;

	_mixer = mixer;

	for (i = 0; i < 4; i++) {
		_atten[i] = 0xFF;
		_history[i] = 0;
	}

	_discStream = nullptr;

	_desc = nullptr;
	_memory = nullptr;
	_status = nullptr;

	_mapStream = nullptr;
	_mapActive = false;
	_mapEnded = false;
	_mapLooping = false;
	_mapAddress = nullptr;
	_mapGroups = 0;
	_mapGroup = 0;
	_mapLoopStart = 0;
	_mapLoopEnd = 0;
	_mapCoding = 0;
	_mapEpoch = 0;
	_mapDueFrames = 0;
}

CdiAudio::~CdiAudio() {
	stopDisc();
	stopMap();

	delete _desc;
	delete[] _memory;
}

void CdiAudio::resetDecoder() {
	int32 i;

	for (i = 0; i < 4; i++)
		_history[i] = 0;
}

bool CdiAudio::isSupportedCoding(byte coding) {
	if ((coding & 0x03) > 1)
		return false;

	if ((coding & 0x30) != 0 || (coding & 0x40) != 0)
		return false;

	return (coding & 0x0C) == 0x00 || (coding & 0x0C) == 0x04;
}

int16 CdiAudio::decodeSample(byte param, int16 sample, int16 *history) {
	const int16 *filter = kFilterCoefficients[(param >> 4) & 3];
	int32 range = param & 0x0F;
	int32 value;

	if (range > 12)
		range = 12;

	value = sample;
	value = (value >> range) + (((int32)filter[0] * history[0] + (int32)filter[1] * history[1] + 128) >> 8);

	if (value < -32768)
		value = -32768;

	if (value > 32767)
		value = 32767;

	history[1] = history[0];
	history[0] = (int16)value;

	return (int16)value;
}

int16 CdiAudio::clampSample(float value) {
	if (value < -32768.0f)
		value = -32768.0f;

	if (value > 32767.0f)
		value = 32767.0f;

	return (int16)value;
}

void CdiAudio::decodeUnit(int32 channel, byte param, const byte *data, int32 shift, int16 *out) {
	int16 *history = &_history[channel << 1];
	int16 sample;
	int32 i;

	for (i = 0; i < 28; i++) {
		sample = (int16)(uint16)(((*data >> shift) & 0x0F) << 12);
		out[i] = decodeSample(param, sample, history);
		data += 4;
	}
}

int32 CdiAudio::decodeGroups(byte coding, const byte *data, int32 groups, byte *out) {
	int16 samples[2][kRunGroups * 28 * 8];
	bool stereo = (coding & 0x03) == 0x01;
	bool halfRate = (coding & 0x0C) == 0x04;
	int32 unitsPerChannel = stereo ? 4 : 8;
	float scaleLL = _atten[0] / 255.0f;
	float scaleLR = _atten[1] / 255.0f;
	float scaleRR = _atten[2] / 255.0f;
	float scaleRL = _atten[3] / 255.0f;
	const byte *group;
	int32 offset = 0;
	int32 channel;
	int32 index;
	int32 unit;
	int32 i;
	int32 written = 0;
	int16 sampleL;
	int16 sampleR;
	int16 outL = 0;
	int16 outR = 0;
	int16 prevL;
	int16 prevR;
	int16 midL;
	int16 midR;

	if (!isSupportedCoding(coding) || groups < 0 || groups > kRunGroups)
		return -1;

	for (i = 0; i < groups; i++) {
		group = data + i * kGroupSize;

		for (unit = 0; unit < 8; unit++) {
			channel = stereo ? (unit & 1) : 0;
			index = stereo ? offset + (unit >> 1) * 28 : offset + unit * 28;
			decodeUnit(channel, group[kHeaderOffsets[unit]], group + kDataOffsets[unit], (unit & 1) ? 4 : 0, &samples[channel][index]);
		}

		offset += 28 * unitsPerChannel;
	}

	for (i = 0; i < offset; i++) {
		sampleL = samples[0][i];
		sampleR = samples[stereo ? 1 : 0][i];

		prevL = outL;
		prevR = outR;
		outL = clampSample(sampleL * scaleLL + sampleR * scaleRL);
		outR = clampSample(sampleL * scaleLR + sampleR * scaleRR);

		if (halfRate) {
			midL = i ? (int16)((prevL + outL) >> 1) : outL;
			midR = i ? (int16)((prevR + outR) >> 1) : outR;
			WRITE_LE_INT16(out + written * 4, midL);
			WRITE_LE_INT16(out + written * 4 + 2, midR);
			written++;
		}

		WRITE_LE_INT16(out + written * 4, outL);
		WRITE_LE_INT16(out + written * 4 + 2, outR);
		written++;
	}

	return written;
}

void CdiAudio::playStream(Audio::QueuingAudioStream *stream, Audio::SoundHandle *handle) {
	_mixer->playStream(Audio::Mixer::kSFXSoundType, handle, stream, -1, Audio::Mixer::kMaxChannelVolume, 0, DisposeAfterUse::YES);
}

void CdiAudio::queueSilence(Audio::QueuingAudioStream *stream, int32 milliseconds) {
	int32 frames = milliseconds * kOutputRate / 1000;
	byte *buffer = (byte *)calloc(frames, 4);

	stream->queueBuffer(buffer, frames * 4, DisposeAfterUse::YES, Audio::FLAG_16BITS | Audio::FLAG_STEREO | Audio::FLAG_LITTLE_ENDIAN);
}

void CdiAudio::playDiscSector(byte coding, const byte *data) {
	byte *buffer = (byte *)malloc(kMaxRunFrames * 4);
	int32 frames = decodeGroups(coding, data, kRunGroups, buffer);
	bool starting;

	if (frames < 0) {
		free(buffer);
		return;
	}

	starting = _discStream == nullptr;

	if (starting)
		_discStream = Audio::makeQueuingAudioStream(kOutputRate, true);

	if (_discStream->numQueuedStreams() == 0)
		queueSilence(_discStream, kPrerollMs);

	_discStream->queueBuffer(buffer, frames * 4, DisposeAfterUse::YES, Audio::FLAG_16BITS | Audio::FLAG_STEREO | Audio::FLAG_LITTLE_ENDIAN);

	if (starting)
		playStream(_discStream, &_discHandle);
}

void CdiAudio::stopDisc() {
	if (_discStream == nullptr)
		return;

	_mixer->stopHandle(_discHandle);
	_discStream = nullptr;
}

void CdiAudio::setAttenuation(uint32 attenuation) {
	byte value;
	int32 i;

	for (i = 0; i < 4; i++) {
		value = (byte)(attenuation >> (24 - 8 * i));

		if (value < ARRAYSIZE(kAttenuationGains))
			_atten[i] = kAttenuationGains[value];
		else
			_atten[i] = 0;
	}
}

int32 CdiAudio::smCreat(int32 mode, int32 groups, byte **memory) {
	if (_desc != nullptr) {
		warning("CdiAudio::smCreat(): The sound map already exists");
		return -1;
	}

	if (groups <= 0 || groups > 0xFFFF) {
		warning("CdiAudio::smCreat(): The size of %d groups is not valid", groups);
		return -1;
	}

	_memory = new byte[groups * kGroupSize]();
	_desc = new SoundmapDesc();
	_desc->id = kMapId;
	_desc->address = _memory;
	_desc->size = groups * kGroupSize;
	_desc->current = _memory;
	_desc->groups = (uint16)groups;
	_desc->coding = (byte)mode;

	*memory = _memory;

	return kMapId;
}

SoundmapDesc *CdiAudio::smInfo(int32 id) {
	if (id != kMapId)
		return nullptr;

	return _desc;
}

int32 CdiAudio::smOut(int32 id, DsStatBlock *block, uint32 now) {
	Audio::QueuingAudioStream *stream;

	if (id != kMapId || _desc == nullptr)
		return -1;

	if (_desc->address == nullptr || !isSupportedCoding(_desc->coding)) {
		warning("CdiAudio::smOut(): The sound map cannot be played");
		return -1;
	}

	stopMap();
	resetDecoder();

	_status = block;
	_status->status &= 0xFFFE;

	_mapAddress = _desc->address;
	_mapGroups = _desc->groups;
	_mapCoding = _desc->coding;
	_mapGroup = 0;
	_mapEnded = false;
	_mapLooping = _desc->loopCount != 0;
	_mapLoopStart = _desc->loopStart;
	_mapLoopEnd = _desc->loopEnd;
	_desc->loopCounter = _desc->loopCount;

	if (_mapLooping && (_mapLoopEnd >= _mapGroups || _mapLoopStart > _mapLoopEnd)) {
		warning("CdiAudio::smOut(): The loop points are outside of the sound map");
		_mapLooping = false;
	}

	stream = Audio::makeQueuingAudioStream(kOutputRate, true);
	_mapStream = stream;
	_mapActive = true;
	_mapDueFrames = 0;

	if (_mapLooping) {
		startMapClock(now);
		pump(now);
	} else {
		while (queueMapRun()) {
		}

		finishMapStream();
	}

	playStream(stream, &_mapHandle);

	return 0;
}

int32 CdiAudio::smOff() {
	stopMap();

	return 0;
}

int32 CdiAudio::smClose(int32 id) {
	if (id != kMapId || _desc == nullptr)
		return -1;

	stopMap();

	delete _desc;
	_desc = nullptr;

	delete[] _memory;
	_memory = nullptr;

	return 0;
}

int32 CdiAudio::sdLoop(int32 id, int32 start, int32 end, int32 count) {
	if (id != kMapId || _desc == nullptr)
		return -1;

	_desc->loopStart = (uint16)start;
	_desc->loopEnd = (uint16)end;
	_desc->loopCount = (uint16)count;

	return 0;
}

bool CdiAudio::queueMapRun() {
	int32 limit;
	int32 groups;
	int32 frames;
	byte *buffer;

	if (_mapEnded)
		return false;

	limit = _mapLooping ? _mapLoopEnd + 1 : _mapGroups;
	groups = limit - _mapGroup;

	if (groups > kRunGroups)
		groups = kRunGroups;

	if (groups <= 0) {
		_mapEnded = true;
		return false;
	}

	_desc->current = _mapAddress + _mapGroup * kGroupSize;
	_desc->groupNumber = (uint16)_mapGroup;

	buffer = (byte *)malloc(kMaxRunFrames * 4);
	frames = decodeGroups(_mapCoding, _desc->current, groups, buffer);

	if (frames < 0) {
		free(buffer);
		_mapEnded = true;
		return false;
	}

	_mapStream->queueBuffer(buffer, frames * 4, DisposeAfterUse::YES, Audio::FLAG_16BITS | Audio::FLAG_STEREO | Audio::FLAG_LITTLE_ENDIAN);
	_mapDueFrames += frames;
	_mapGroup += groups;

	if (_mapGroup >= limit) {
		if (_mapLooping && _desc->loopCounter != 0) {
			_desc->loopCounter--;
			_mapGroup = _mapLoopStart;
		} else {
			_mapEnded = true;
		}
	}

	return true;
}

void CdiAudio::startMapClock(uint32 now) {
	_mapEpoch = now;
	_mapDueFrames = 0;
	queueSilence(_mapStream, kPrerollMs);
}

void CdiAudio::finishMapStream() {
	_mapStream->finish();
	_mapStream = nullptr;
}

void CdiAudio::completeMap() {
	_mapActive = false;

	if (_status != nullptr) {
		_status->status |= 1;
		_status = nullptr;
	}
}

void CdiAudio::stopMap() {
	if (!_mapActive)
		return;

	_mixer->stopHandle(_mapHandle);
	_mapStream = nullptr;
	completeMap();
}

void CdiAudio::pump(uint32 now) {
	uint64 elapsed;

	if (!_mapActive)
		return;

	if (_mapStream == nullptr) {
		if (!_mixer->isSoundHandleActive(_mapHandle))
			completeMap();

		return;
	}

	elapsed = (uint64)(uint32)(now - _mapEpoch) * kOutputRate / 1000;

	if (elapsed > _mapDueFrames + kMaxLagFrames) {
		startMapClock(now);
		elapsed = 0;
	}

	while (elapsed >= _mapDueFrames && queueMapRun()) {
	}

	if (_mapEnded)
		finishMapStream();
}

void BoltEngine::termSoundMap() {
	waitSoundMap();
	termDefault();
}

int16 BoltEngine::playSoundMap(byte *member) {
	if (member == nullptr)
		return 0;

	if (_boltSoundDesc == nullptr) {
		warning("BoltEngine::playSoundMap(): The sound map is not available");
		return 0;
	}

	_soundMapStat.status = 0;
	_soundMapStat.signal = 0;

	_boltSoundDesc->address = member + 8;
	_boltSoundDesc->size = READ_BE_UINT32(member + 4);
	_boltSoundDesc->groups = READ_BE_UINT16(member + 2);
	_boltSoundDesc->coding = member[1];

	if (_audio->smOut(_boltSoundMapId, &_soundMapStat, _system->getMillis()) == -1) {
		_soundMapStat.status = 1;
		return 0;
	}

	_soundMapStarted = 1;

	return 1;
}

int16 BoltEngine::soundMapStatus() {
	if (!(_soundMapStat.status & 1))
		pumpSignals();

	if (_soundMapStat.status & 1) {
		_soundMapStarted = 0;
		return 0;
	}

	return shouldQuit() ? 0 : 1;
}

int16 BoltEngine::waitSoundMap() {
	while (soundMapStatus() != 0) {
	}

	return 1;
}

int16 BoltEngine::abortSoundMap() {
	if (_soundMapStarted) {
		_audio->smOff();
		_soundMapStarted = 0;
	}

	return 1;
}

bool BoltEngine::createSoundMap() {
	byte *memory = nullptr;
	int32 groups = (int32)((uint32)(_resourceIndexCount * 4 + 0x900) / 0x900) * 0x12;

	_boltSoundMapId = _audio->smCreat(4, groups, &memory);

	if (_boltSoundMapId == -1) {
		warning("BoltEngine::createSoundMap(): The sound map could not be created");
		return false;
	}

	_boltSoundDesc = _audio->smInfo(_boltSoundMapId);

	return true;
}

void BoltEngine::termAudio() {
	if (_fhaStarted || _fhaAlarmId != -1 || _fhaAlarmSignal != 0)
		fhAudioTerm();

	almDelete(0);

	if (_boltSoundDesc != nullptr) {
		_audio->smClose(_boltSoundMapId);
		_boltSoundDesc = nullptr;
	}

	_audio->stopDisc();
}

int32 BoltEngine::almCycle(int32 signal, int32 interval) {
	uint64 period;
	int32 slot;

	if (interval == 0) {
		_compositor->setErrno(kErrAlarmParam);
		return -1;
	}

	if (interval < 0)
		period = (uint64)((uint32)interval & 0x7FFFFFFF) * 1000 / 256;
	else
		period = (uint64)(uint32)interval * 10;

	if (period == 0) {
		_compositor->setErrno(kErrAlarmParam);
		return -1;
	}

	if (period > 0x7FFFFFFF) {
		warning("BoltEngine::almCycle(): The interval 0x%X is too long", (uint32)interval);
		_compositor->setErrno(kErrAlarmParam);
		return -1;
	}

	for (slot = 0; slot < kAlarmCount; slot++) {
		if (_alarms[slot].id == 0)
			break;
	}

	if (slot == kAlarmCount) {
		_compositor->setErrno(kErrAlarmFull);
		return -1;
	}

	_alarmNextId++;
	if (_alarmNextId <= 0)
		_alarmNextId = 1;

	_alarms[slot].id = _alarmNextId;
	_alarms[slot].signal = signal;
	_alarms[slot].period = (uint32)period;
	_alarms[slot].next = _system->getMillis() + (uint32)period;

	return _alarms[slot].id;
}

int32 BoltEngine::almDelete(int32 id) {
	bool found = id == 0;
	int32 slot;

	for (slot = 0; slot < kAlarmCount; slot++) {
		if (id == 0 || _alarms[slot].id == id) {
			_alarms[slot] = AlarmEntry();
			found = true;
		}
	}

	if (!found) {
		_compositor->setErrno(kErrAlarmId);
		return -1;
	}

	return 0;
}

void BoltEngine::pumpAlarms(uint32 now) {
	int32 slot;
	int32 fired;

	for (slot = 0; slot < kAlarmCount; slot++) {
		fired = 0;

		while (_alarms[slot].id != 0 && (int32)(now - _alarms[slot].next) >= 0 && fired < 3) {
			_alarms[slot].next += _alarms[slot].period;
			fired++;
			dispatchSignal(_alarms[slot].signal);
		}

		if (_alarms[slot].id != 0 && (int32)(now - _alarms[slot].next) >= 0)
			_alarms[slot].next = now + _alarms[slot].period;
	}
}

int16 BoltEngine::fhAudioInit(byte *start, int16 sectors, int16 period) {
	if (_boltSoundDesc == nullptr) {
		warning("BoltEngine::fhAudioInit(): The sound map is not available");
		return 0;
	}

	_fhaDescriptor = *_boltSoundDesc;

	_boltSoundDesc->current = start;
	_boltSoundDesc->address = start;
	_boltSoundDesc->size = (int32)sectors * 0x900;
	_boltSoundDesc->groups = (uint16)(sectors * 0x12);

	fhAudioLevel(2);

	_fhaRingWrite = _boltSoundDesc->address;
	_fhaRingTracked = _boltSoundDesc->address;
	_fhaRingStart = _boltSoundDesc->address;
	_fhaRingEnd = _boltSoundDesc->address + _boltSoundDesc->size;
	_fhaPlayMask = 0;
	_fhaLastMode = 0;
	_fhaFeedId = 1;

	memset(_boltSoundDesc->address, 0, _boltSoundDesc->size);

	fhaChannelInit(_fhaQueue[0], &_fhaWriteIndex[0], &_fhaReadIndex[0]);
	fhaChannelInit(_fhaQueue[1], &_fhaWriteIndex[1], &_fhaReadIndex[1]);

	_fhaAlarmSignal = addSignal(fhaAlarmCb, 0);
	if (_fhaAlarmSignal == 0) {
		fhAudioTerm();
		return 0;
	}

	_fhaAlarmId = almCycle(_fhaAlarmSignal, period);
	if (_fhaAlarmId == -1) {
		fhAudioTerm();
		return 0;
	}

	if (scAtten(_aPath, 0) == -1) {
		fhAudioTerm();
		return 0;
	}

	if (_audio->sdLoop(_boltSoundMapId, 0, (int16)_boltSoundDesc->groups - 1, 0xFFFF) == -1) {
		fhAudioTerm();
		return 0;
	}

	_fhaStat.status = 0;
	_fhaStat.signal = 0;

	if (_audio->smOut(_boltSoundMapId, &_fhaStat, _system->getMillis()) == -1) {
		fhAudioTerm();
		return 0;
	}

	_fhaStarted = 1;

	return 1;
}

void BoltEngine::fhaChannelInit(FhAudioSlot *queue, int16 *writeIndex, int16 *readIndex) {
	int16 i;

	for (i = 0; i <= 9; i++)
		queue[i] = FhAudioSlot();

	*writeIndex = 0;
	*readIndex = 0;
}

int16 BoltEngine::fhAudioTerm() {
	if (_boltSoundDesc == nullptr) {
		warning("BoltEngine::fhAudioTerm(): The sound map is not available");
		return 0;
	}

	if (_fhaStarted) {
		_audio->smOff();
		_fhaStarted = 0;
	}

	if (_fhaAlarmId != -1) {
		almDelete(_fhaAlarmId);
		_fhaAlarmId = -1;
	}

	if (_fhaAlarmSignal != 0) {
		removeSignal(_fhaAlarmSignal);
		_fhaAlarmSignal = 0;
	}

	*_boltSoundDesc = _fhaDescriptor;

	return 1;
}

int16 BoltEngine::fhAudioLevel(int16 level) {
	if (level < 2 || level > 5)
		return 0;

	if (level & 1)
		_fhaSourceMono = 0;
	else
		_fhaSourceMono = 1;

	_boltSoundDesc->coding = kLevelTable[((level | 1) << 1) + 1];

	return 1;
}

int16 BoltEngine::fhAudioStart(int16 mask) {
	_fhaPlayMask |= mask;

	return 1;
}

int16 BoltEngine::fhAudioStop(int16 mask) {
	_fhaPlayMask &= ~mask;

	if (mask & 1)
		fhaChannelInit(_fhaQueue[0], &_fhaWriteIndex[0], &_fhaReadIndex[0]);

	if (mask & 2)
		fhaChannelInit(_fhaQueue[1], &_fhaWriteIndex[1], &_fhaReadIndex[1]);

	return 1;
}

int32 BoltEngine::fhAudioStatus(int16 mask) {
	int16 result = _fhaLastMode;

	if (_fhaQueue[0][_fhaReadIndex[0]].chunks != 0)
		result |= 1;

	if (_fhaQueue[1][_fhaReadIndex[1]].chunks != 0)
		result |= 2;

	return result & mask;
}

int32 BoltEngine::fhAudioFeed(byte *address, int16 sectors, FhAudioFunc callback, int32 argument, int16 mask) {
	int32 id = _fhaFeedId;

	_fhaFeedId++;

	if (mask & 1) {
		if (!fhaBlockInsert(address, sectors, callback, argument, id, _fhaQueue[0], &_fhaWriteIndex[0]))
			return 0;
	}

	if (mask & 2) {
		if (!fhaBlockInsert(address, sectors, callback, argument, id, _fhaQueue[1], &_fhaWriteIndex[1]))
			return 0;
	}

	return id;
}

int16 BoltEngine::fhaBlockInsert(byte *address, int16 sectors, FhAudioFunc callback, int32 argument, int32 id, FhAudioSlot *queue, int16 *writeIndex) {
	FhAudioSlot *slot = &queue[*writeIndex];

	if (slot->chunks != 0)
		return 0;

	slot->id = id;
	slot->callback = callback;
	slot->argument = argument;
	slot->cursor = address;
	slot->chunks = (uint16)(sectors * (_fhaSourceMono ? 6 : 3));

	(*writeIndex)++;
	if (*writeIndex > 9)
		*writeIndex = 0;

	return 1;
}

void BoltEngine::fhaAlarm(int32 arg) {
	if (_fhaRingTracked != _boltSoundDesc->current)
		_fhaRingTracked = _boltSoundDesc->current;

	fhaAudioInsert();

	_boltSoundDesc->loopCounter = 0xFFFF;
}

void BoltEngine::fhaAudioInsert() {
	FhAudioSlot *first;
	FhAudioSlot *second;
	bool firstActive;
	bool secondActive;

	if (_fhaRingWrite == _fhaRingTracked)
		return;

	first = &_fhaQueue[0][_fhaReadIndex[0]];
	second = &_fhaQueue[1][_fhaReadIndex[1]];

	firstActive = first->chunks != 0 && (_fhaPlayMask & 1) != 0;
	secondActive = second->chunks != 0 && (_fhaPlayMask & 2) != 0;

	if (firstActive && secondActive) {
		if (_fhaSourceMono)
			fhaMixMonoToStereo(first->cursor, second->cursor, _fhaRingWrite, 3);
		else
			fhaMixStereoToStereo(first->cursor, second->cursor, _fhaRingWrite, 6);

		_fhaLastMode = 3;
	} else if (firstActive && !secondActive) {
		if (_fhaSourceMono)
			fhaMixMonoToStereo(first->cursor, _fhaSilence, _fhaRingWrite, 3);
		else
			memcpy(_fhaRingWrite, first->cursor, 0x300);

		_fhaLastMode = 1;
	} else if (!firstActive && secondActive) {
		if (_fhaSourceMono)
			fhaMixMonoToStereo(_fhaSilence, second->cursor, _fhaRingWrite, 3);
		else
			memcpy(_fhaRingWrite, second->cursor, 0x300);

		_fhaLastMode = 2;
	} else {
		if (READ_UINT32(_fhaRingWrite) != 0)
			memset(_fhaRingWrite, 0, 0x300);

		_fhaLastMode = 0;
	}

	if (firstActive) {
		first->chunks--;

		if (first->chunks != 0) {
			first->cursor += 0x300;

			if (_fhaSourceMono)
				first->cursor -= 0x180;
		} else {
			if (first->callback != nullptr)
				first->callback(first->argument);

			_fhaReadIndex[0]++;
			if (_fhaReadIndex[0] > 9)
				_fhaReadIndex[0] = 0;
		}
	}

	if (secondActive) {
		second->chunks--;

		if (second->chunks != 0) {
			second->cursor += 0x300;

			if (_fhaSourceMono)
				second->cursor -= 0x180;
		} else {
			if (second->callback != nullptr)
				second->callback(second->argument);

			_fhaReadIndex[1]++;
			if (_fhaReadIndex[1] > 9)
				_fhaReadIndex[1] = 0;
		}
	}

	_fhaRingWrite += 0x300;
	if (_fhaRingWrite >= _fhaRingEnd)
		_fhaRingWrite = _fhaRingStart;
}

void BoltEngine::fhaMixStereoToStereo(const byte *first, const byte *second, byte *dest, int32 count) {
	int32 i;

	for (i = 0; i < count * kFhaGroupSize; i++)
		dest[i] = first[i] | second[i];
}

void BoltEngine::fhaMixMonoToStereo(const byte *source1, const byte *source2, byte *dest, int32 count) {
	int32 iteration;
	int32 row;
	int32 half;
	int32 headerBase;
	int32 dataBase;
	int32 pair;
	byte byte1;
	byte byte2;

	for (iteration = 0; iteration < count; iteration++) {
		for (half = 0; half < 2; half++) {
			headerBase = half * 8;
			dataBase = 16 + half * 2;

			dest[0] = source2[headerBase];
			dest[1] = source1[headerBase];
			dest[2] = source2[headerBase + 1];
			dest[3] = source1[headerBase + 1];
			memcpy(dest + 4, dest, 4);
			dest[8] = source2[headerBase + 2];
			dest[9] = source1[headerBase + 2];
			dest[10] = source2[headerBase + 3];
			dest[11] = source1[headerBase + 3];
			memcpy(dest + 12, dest + 8, 4);

			for (row = 0; row < 28; row++) {
				for (pair = 0; pair < 2; pair++) {
					byte1 = source1[dataBase + row * 4 + pair];
					byte2 = source2[dataBase + row * 4 + pair];
					dest[16 + row * 4 + pair * 2] = (byte)((byte2 & 0x0F) | ((byte1 & 0x0F) << 4));
					dest[16 + row * 4 + pair * 2 + 1] = (byte)((byte1 & 0xF0) | (byte2 >> 4));
				}
			}

			dest += kFhaGroupSize;
		}

		source1 += kFhaGroupSize;
		source2 += kFhaGroupSize;
	}
}

void BoltEngine::termSoundMapCb() {
	((BoltEngine *)g_engine)->termSoundMap();
}

void BoltEngine::fhaAlarmCb(int32 arg) {
	((BoltEngine *)g_engine)->fhaAlarm(arg);
}

} // End of namespace Bolt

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

#include "common/system.h"
#include "common/textconsole.h"
#include "common/util.h"

#include "topgun/games/tama/tama7th.h"
#include "topgun/libraries/audio/midi.h"

namespace Topgun {

bool Tama7thPlugin::midiInit() {
	for (uint32 i = 0; i < kTama7thMidiVoiceCount; i++)
		_context->midiVoices[i] = TamaMidiVoice();

	_context->midiDrumChannel = kTama7thMidiDrumChannel;

	bool remapDrums = false;
	_host->audioOpenMidiDevice(remapDrums);

	if (remapDrums)
		_context->midiDrumChannel = kTama7thMidiRemappedDrumChannel;

	_context->midiFirstChannel = kTama7thMidiDefaultFirstChannel;
	_context->midiLastChannel = kTama7thMidiDefaultLastChannel;
	buildMidiChannelAssignmentTable();

	_context->midiActive = false;
	registerIdleCallback(&Tama7thPlugin::midiVoiceExpiryIdleTick);

	return true;
}

void Tama7thPlugin::midiShutdown() {
	midiStopAll();
	unregisterIdleCallback(&Tama7thPlugin::midiVoiceExpiryIdleTick);
}

void Tama7thPlugin::buildMidiChannelAssignmentTable() {
	uint32 offset = 0;
	uint32 rangeSize = _context->midiLastChannel - _context->midiFirstChannel + 1;

	_context->midiChannelTable[kTama7thMidiDrumChannel] = _context->midiDrumChannel;

	for (uint32 channel = 0; channel < kTama7thMidiChannelCount; channel++) {
		if (channel == kTama7thMidiDrumChannel)
			continue;

		if (_context->midiFirstChannel <= channel && _context->midiLastChannel >= channel) {
			offset = 0;
			_context->midiChannelTable[channel] = channel;
		} else {
			_context->midiChannelTable[channel] = _context->midiFirstChannel + offset;
			offset++;
		}

		if (rangeSize <= offset)
			offset = 0;
	}
}

int32 Tama7thPlugin::midiPlayController(int32 channel, int32 controller, int32 value) {
	byte data1 = (byte)((uint32)controller - 1);
	byte data2 = (byte)((uint32)value - 1);
	uint32 index = (uint32)channel - 1;

	if (index > kTama7thMidiLastChannel)
		index = kTama7thMidiLastChannel;

	bool remapDrums = false;
	MidiSequencer *device = _host->audioOpenMidiDevice(remapDrums);
	if (!device)
		return 1;

	device->send(_context->midiChannelTable[index] | ((uint32)data2 << 16) | ((uint32)data1 << 8) | kTama7thMidiControlChange);

	return 1;
}

int32 Tama7thPlugin::midiPlayNote(int32 channel, int32 program, int32 note, int32 velocity, uint32 duration) {
	uint32 index = (uint32)channel - 1;
	uint32 programNumber = (uint32)program - 1;
	uint32 noteNumber = (uint32)note - 1;
	uint32 noteVelocity = (uint32)velocity - 1;

	midiVoiceExpiryIdleTick();

	if (index > kTama7thMidiLastChannel)
		index = kTama7thMidiLastChannel;

	if (programNumber > kTama7thMidiMaxData)
		programNumber = 0;

	if (noteNumber > kTama7thMidiMaxData)
		noteNumber = kTama7thMidiDefaultNote;

	if (noteVelocity > kTama7thMidiMaxData)
		noteVelocity = kTama7thMidiMaxData;

	if (!midiChannelHasNoProgramConflict(index, programNumber))
		allocateMidiChannelForProgram(index, programNumber);

	playMidiNoteOn(_context->midiChannelTable[index], programNumber, noteNumber, noteVelocity, duration);

	return 1;
}

void Tama7thPlugin::allocateMidiChannelForProgram(uint32 channel, uint32 program) {
	int32 bestDistance = kTama7thMidiMaxProgramDistance;
	uint32 bestChannel = 0;
	bool used[kTama7thMidiChannelCount] = {};

	for (uint32 i = 0; i < kTama7thMidiVoiceCount; i++) {
		const TamaMidiVoice &voice = _context->midiVoices[i];

		if (!voice.active || program == voice.program)
			continue;

		int32 distance = ABS((int32)(voice.program - program));
		if (distance < bestDistance) {
			bestDistance = distance;
			bestChannel = voice.channel;
		}

		if (voice.channel < kTama7thMidiChannelCount)
			used[voice.channel] = true;
		else
			warning("Tama7thPlugin::allocateMidiChannelForProgram(): the channel %u of a voice does not exist", voice.channel);
	}

	uint32 assigned = bestChannel;

	for (uint32 candidate = _context->midiFirstChannel; candidate <= _context->midiLastChannel; candidate++) {
		if (candidate >= kTama7thMidiChannelCount) {
			warning("Tama7thPlugin::allocateMidiChannelForProgram(): the channel %u does not exist", candidate);
			break;
		}

		if (!used[candidate]) {
			assigned = candidate;
			break;
		}
	}

	_context->midiChannelTable[channel] = assigned;
}

bool Tama7thPlugin::midiChannelHasNoProgramConflict(uint32 channel, uint32 program) const {
	if (channel == kTama7thMidiDrumChannel)
		return true;

	for (uint32 i = 0; i < kTama7thMidiVoiceCount; i++) {
		const TamaMidiVoice &voice = _context->midiVoices[i];

		if (voice.active && voice.channel == _context->midiChannelTable[channel] && voice.program != program)
			return false;
	}

	return true;
}

void Tama7thPlugin::playMidiNoteOn(uint32 channel, uint32 program, uint32 note, uint32 velocity, uint32 duration) {
	bool remapDrums = false;
	MidiSequencer *device = _host->audioOpenMidiDevice(remapDrums);
	if (!device)
		return;

	device->send(channel | (program << 8) | kTama7thMidiProgramChange);
	device->send(channel | (velocity << 16) | (note << 8) | kTama7thMidiNoteOn);

	TamaMidiVoice &voice = _context->midiVoices[allocateMidiVoiceSlot()];
	voice.active = true;
	voice.channel = channel;
	voice.note = note;
	voice.program = program;
	voice.startTime = g_system->getMillis();
	voice.duration = duration;

	_context->midiActive = true;
}

uint32 Tama7thPlugin::allocateMidiVoiceSlot() {
	for (uint32 i = 0; i < kTama7thMidiVoiceCount - 1; i++) {
		if (!_context->midiVoices[i].active)
			return i;
	}

	stopMidiVoiceAtSlot(kTama7thMidiVoiceCount - 1);

	return kTama7thMidiVoiceCount - 1;
}

void Tama7thPlugin::stopMidiVoiceAtSlot(uint32 slot) {
	bool remapDrums = false;
	MidiSequencer *device = _host->audioOpenMidiDevice(remapDrums);
	if (!device)
		return;

	TamaMidiVoice &voice = _context->midiVoices[slot];
	device->send(voice.channel | (voice.note << 8) | kTama7thMidiNoteOff);
	voice.active = false;

	refreshMidiActiveFlag();
}

void Tama7thPlugin::refreshMidiActiveFlag() {
	for (uint32 i = 0; i < kTama7thMidiVoiceCount; i++) {
		if (_context->midiVoices[i].active)
			return;
	}

	_context->midiActive = false;
}

int32 Tama7thPlugin::midiPlayPitchBend(int32 channel, int32 bend) {
	uint32 value = (uint32)bend + kTama7thMidiPitchBendCenter;
	uint32 index = (uint32)channel - 1;

	if (index >= kTama7thMidiChannelCount)
		index = kTama7thMidiLastChannel;

	bool remapDrums = false;
	MidiSequencer *device = _host->audioOpenMidiDevice(remapDrums);
	if (!device)
		return 1;

	uint32 high = (value & kTama7thMidiPitchBendHighBits) >> 7;
	uint32 low = value & kTama7thMidiPitchBendLowBits;
	device->send(_context->midiChannelTable[index] | (high << 16) | (low << 8) | kTama7thMidiPitchBend);

	return kTama7thMidiPitchBendResult;
}

int32 Tama7thPlugin::midiPlaySetChannels(uint32 first, uint32 last) {
	midiStopAll();

	if (first > kTama7thMidiLastChannel)
		first = kTama7thMidiDefaultFirstChannel;

	if (last > kTama7thMidiLastChannel)
		last = kTama7thMidiDefaultLastChannel;

	_context->midiFirstChannel = first - 1;
	_context->midiLastChannel = last - 1;
	buildMidiChannelAssignmentTable();

	return 1;
}

int32 Tama7thPlugin::midiStopNote(int32 channel, int32 note) {
	uint32 index = (uint32)channel - 1;

	if (index >= kTama7thMidiChannelCount)
		index = kTama7thMidiLastChannel;

	int slot = findMidiVoiceSlotByChannelAndNote(_context->midiChannelTable[index], (uint32)note - 1);
	if (slot >= 0)
		stopMidiVoiceAtSlot(slot);

	return 1;
}

int Tama7thPlugin::findMidiVoiceSlotByChannelAndNote(uint32 channel, uint32 note) const {
	for (uint32 i = 0; i < kTama7thMidiVoiceCount; i++) {
		const TamaMidiVoice &voice = _context->midiVoices[i];

		if (voice.active && voice.note == note && voice.channel == channel)
			return i;
	}

	return -1;
}

int32 Tama7thPlugin::midiStopAll() {
	for (uint32 i = 0; i < kTama7thMidiVoiceCount; i++) {
		if (_context->midiVoices[i].active)
			stopMidiVoiceAtSlot(i);
	}

	return 1;
}

void Tama7thPlugin::midiVoiceExpiryIdleTick() {
	if (!_context->midiActive)
		return;

	uint32 now = g_system->getMillis();

	for (uint32 i = 0; i < kTama7thMidiVoiceCount; i++) {
		const TamaMidiVoice &voice = _context->midiVoices[i];

		if (voice.active && voice.duration + voice.startTime < now)
			stopMidiVoiceAtSlot(i);
	}
}

int32 Tama7thPlugin::volumeSetWaveVolume(int32 level) {
	uint32 volume = (uint16)((uint32)level * kTama7thFullVolume / kTama7thMaxVolumeLevel);

	_host->audioSetWaveVolume(volume | (volume << 16));

	return 1;
}

int32 Tama7thPlugin::volumeGetWaveVolume() {
	return (uint16)_host->audioGetWaveVolume() >> kTama7thVolumeLevelShift;
}

int32 Tama7thPlugin::volumeGetWaveIncrements() const {
	return kTama7thVolumeIncrements;
}

int32 Tama7thPlugin::volumeSetMidiVolume(int32 level) {
	uint32 volume = (uint16)((uint32)level * kTama7thFullVolume / kTama7thMaxVolumeLevel);

	_host->audioSetMidiVolume(volume | (volume << 16));

	return 1;
}

int32 Tama7thPlugin::volumeGetMidiVolume() {
	return (uint16)_host->audioGetMidiVolume() >> kTama7thVolumeLevelShift;
}

int32 Tama7thPlugin::volumeGetMidiIncrements() const {
	return kTama7thVolumeIncrements;
}

} // End of namespace Topgun

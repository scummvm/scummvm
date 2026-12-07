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

#include "audio/mididrv.h"
#include "audio/mpu401.h"
#include "audio/musicplugin.h"
#include "audio/ym2149.h"
#include "common/mutex.h"
#include "common/translation.h"
#include "common/util.h"

namespace {

const int kTimerHz = 100;
const int kNumVoices = 3;
const int kMaxLevel = 15;
const int kOctave = 12 * 64;

// rates in volume levels per second
struct Envelope {
	uint16 attack;
	uint16 decay;
	uint8 sustain;
	uint16 release;
};

const Envelope kFamilyEnvelopes[16] = {
	{   0,  4, 15,  60 },	// piano
	{   0, 10, 15,  60 },	// chromatic percussion
	{   0,  0,  0,  80 },	// organ
	{   0,  5, 15,  60 },	// guitar
	{   0,  3,  4,  80 },	// bass
	{ 150,  0,  1,  20 },	// strings
	{ 150,  1,  2,  20 },	// ensemble
	{ 500,  4,  2,  40 },	// brass
	{ 500,  2,  1,  40 },	// reed
	{ 300,  1,  1,  40 },	// pipe
	{   0,  2,  1,  50 },	// synth lead
	{  75,  0,  1,  15 },	// synth pad
	{ 150,  0,  2,  20 },	// synth effects
	{   0,  6, 15,  60 },	// ethnic
	{   0, 15, 15,  80 },	// percussive
	{   0,  3,  4,  40 }	// sound effects
};

struct Drum {
	uint8 noise;	// noise period, 0 = no noise
	uint8 note;		// tone, 0 = no tone
	uint8 sweep;	// pitch drop in semitones per tick
	uint16 decay;
};

const Drum kKick       = { 0, 43, 2,  50 };
const Drum kSideStick  = { 3,  0, 0, 120 };
const Drum kSnare      = { 6, 55, 1,  50 };
const Drum kClap       = { 5,  0, 0,  70 };
const Drum kClosedHat  = { 1,  0, 0, 150 };
const Drum kOpenHat    = { 1,  0, 0,  30 };
const Drum kCrash      = { 2,  0, 0,  10 };
const Drum kSplash     = { 2,  0, 0,  20 };
const Drum kRide       = { 1,  0, 0,  20 };
const Drum kRideBell   = { 0, 84, 0,  25 };
const Drum kOther      = { 4,  0, 0,  60 };

Drum findDrum(byte note) {
	switch (note) {
	case 35: case 36:
		return kKick;
	case 37:
		return kSideStick;
	case 38: case 40:
		return kSnare;
	case 39:
		return kClap;
	case 42: case 44:
		return kClosedHat;
	case 46:
		return kOpenHat;
	case 41: case 43: case 45: case 47: case 48: case 50:
		return { 0, (uint8)(43 + (note - 41) * 2), 1, 40 };
	case 49: case 57:
		return kCrash;
	case 52: case 55:
		return kSplash;
	case 51: case 59:
		return kRide;
	case 53:
		return kRideBell;
	default:
		return kOther;
	}
}

} // End of anonymous namespace

class MidiDriver_YM2149 : public MidiDriver {
public:
	MidiDriver_YM2149();
	~MidiDriver_YM2149() override;

	int open() override;
	bool isOpen() const override { return _chip != nullptr; }
	void close() override;
	void send(uint32 b) override;
	void setTimerCallback(void *timerParam, Common::TimerManager::TimerProc timerProc) override;
	uint32 getBaseTempo() override { return 1000000 / kTimerHz; }
	MidiChannel *allocateChannel() override;
	MidiChannel *getPercussionChannel() override { return &_midiChannels[MIDI_RHYTHM_CHANNEL]; }

private:
	enum Stage {
		kStageAttack,
		kStageDecay,
		kStageSustain,
		kStageRelease
	};

	struct Channel {
		byte program;
		byte volume;
		byte expression;
		int16 pitchBend;
		byte pitchBendRange;
		bool sustain;
		uint16 rpn;
	};

	struct Voice {
		int8 channel;	// -1 = free
		byte note;
		byte velocity;
		bool sustained;
		Stage stage;
		int att;		// 8.8 fixed point volume levels
		int level;
		int pitch;		// 1/64 semitones, drums only
		Drum drum;
		uint32 start;

		bool isDrum() const { return channel == MIDI_RHYTHM_CHANNEL; }
	};

	void onTimer();
	void noteOn(byte channel, byte note, byte velocity);
	void noteOff(byte channel, byte note);
	void controlChange(byte channel, byte control, byte value);
	void resetControllers(byte channel);
	void release(Voice &voice);
	void releaseSustained(byte channel);
	int baseLevel(byte channel, byte velocity) const;
	uint16 period(int pitch) const;
	void updateVoices();
	void writeRegisters();

	YM2149::YM2149 *_chip;
	Common::Mutex _mutex;

	void *_timerParam;
	Common::TimerManager::TimerProc _timerProc;

	Channel _channels[MIDI_CHANNEL_COUNT];
	MidiChannel_MPU401 _midiChannels[MIDI_CHANNEL_COUNT];
	Voice _voices[kNumVoices];
	uint32 _ticks;
	int _regs[11];

	uint32 _periods[kOctave];
	uint32 _levelThresholds[kMaxLevel];
};

MidiDriver_YM2149::MidiDriver_YM2149() : _chip(nullptr), _timerParam(nullptr), _timerProc(nullptr), _ticks(0) {
	// 2 MHz YM clock: period = 125000 / frequency, kept here x16 for MIDI note 0
	double p = 16.0 * 125000.0 / 8.1757989156;
	const double step = pow(2.0, -1.0 / kOctave);
	for (int i = 0; i < kOctave; i++, p *= step)
		_periods[i] = (uint32)p;

	// each YM level is about 3 dB
	for (int i = 0; i < kMaxLevel; i++)
		_levelThresholds[i] = (uint32)(127.0 * 127.0 * 127.0 * pow(2.0, (i + 1 - 15.5) / 2.0));

	for (int i = 0; i < MIDI_CHANNEL_COUNT; i++)
		_midiChannels[i].init(this, i);
}

MidiDriver_YM2149::~MidiDriver_YM2149() {
	close();
}

int MidiDriver_YM2149::open() {
	if (_chip)
		return MERR_ALREADY_OPEN;

	_chip = YM2149::Config::create();
	if (!_chip || !_chip->init()) {
		delete _chip;
		_chip = nullptr;
		return MERR_DEVICE_NOT_AVAILABLE;
	}
	_chip->reset();

	for (int i = 0; i < kNumVoices; i++)
		_voices[i].channel = -1;
	for (int i = 0; i < MIDI_CHANNEL_COUNT; i++) {
		_channels[i].program = 0;
		_channels[i].volume = 100;
		resetControllers(i);
	}
	for (uint i = 0; i < ARRAYSIZE(_regs); i++)
		_regs[i] = -1;

	_chip->start(new Common::Functor0Mem<void, MidiDriver_YM2149>(this, &MidiDriver_YM2149::onTimer), kTimerHz);
	return 0;
}

void MidiDriver_YM2149::close() {
	if (!_chip)
		return;

	_chip->stop();
	_chip->reset();
	delete _chip;
	_chip = nullptr;
}

void MidiDriver_YM2149::setTimerCallback(void *timerParam, Common::TimerManager::TimerProc timerProc) {
	_timerParam = timerParam;
	_timerProc = timerProc;
}

MidiChannel *MidiDriver_YM2149::allocateChannel() {
	for (int i = 0; i < MIDI_CHANNEL_COUNT; i++) {
		if (i != MIDI_RHYTHM_CHANNEL && _midiChannels[i].allocate())
			return &_midiChannels[i];
	}
	return nullptr;
}

void MidiDriver_YM2149::send(uint32 b) {
	midiDriverCommonSend(b);
	Common::StackLock lock(_mutex);

	const byte command = b & 0xF0;
	const byte channel = b & 0x0F;
	const byte param1 = (b >> 8) & 0x7F;
	const byte param2 = (b >> 16) & 0x7F;

	switch (command) {
	case MIDI_COMMAND_NOTE_OFF:
		noteOff(channel, param1);
		break;
	case MIDI_COMMAND_NOTE_ON:
		if (param2)
			noteOn(channel, param1, param2);
		else
			noteOff(channel, param1);
		break;
	case MIDI_COMMAND_CONTROL_CHANGE:
		controlChange(channel, param1, param2);
		break;
	case MIDI_COMMAND_PROGRAM_CHANGE:
		_channels[channel].program = param1;
		break;
	case MIDI_COMMAND_PITCH_BEND:
		_channels[channel].pitchBend = ((param2 << 7) | param1) - MIDI_PITCH_BEND_DEFAULT;
		break;
	default:
		break;
	}
}

void MidiDriver_YM2149::noteOn(byte channel, byte note, byte velocity) {
	const int level = baseLevel(channel, velocity);
	if (!level)
		return;

	Voice *voice = nullptr;
	for (int i = 0; i < kNumVoices && !voice; i++) {
		if (_voices[i].channel == channel && _voices[i].note == note)
			voice = &_voices[i];
	}
	for (int i = 0; i < kNumVoices && !voice; i++) {
		if (_voices[i].channel < 0)
			voice = &_voices[i];
	}
	if (!voice) {
		// steal the quietest voice, preferring released and older ones
		voice = &_voices[0];
		for (int i = 1; i < kNumVoices; i++) {
			Voice &v = _voices[i];
			if (v.level < voice->level || (v.level == voice->level
					&& ((v.stage == kStageRelease) > (voice->stage == kStageRelease)
						|| (v.stage == voice->stage && v.start < voice->start))))
				voice = &v;
		}
		if (voice->level > level)
			return;
	}

	voice->channel = channel;
	voice->note = note;
	voice->velocity = velocity;
	voice->sustained = false;
	voice->level = level;
	voice->start = _ticks;
	if (voice->isDrum()) {
		voice->drum = findDrum(note);
		voice->pitch = voice->drum.note * 64;
		voice->stage = kStageRelease;
		voice->att = 0;
	} else if (kFamilyEnvelopes[_channels[channel].program >> 3].attack) {
		voice->stage = kStageAttack;
		voice->att = kMaxLevel << 8;
	} else {
		voice->stage = kStageDecay;
		voice->att = 0;
	}
}

void MidiDriver_YM2149::noteOff(byte channel, byte note) {
	for (int i = 0; i < kNumVoices; i++) {
		Voice &v = _voices[i];
		if (v.channel != channel || v.note != note || v.isDrum() || v.stage == kStageRelease)
			continue;

		if (_channels[channel].sustain)
			v.sustained = true;
		else
			release(v);
	}
}

void MidiDriver_YM2149::release(Voice &voice) {
	voice.sustained = false;
	voice.stage = kStageRelease;
}

void MidiDriver_YM2149::releaseSustained(byte channel) {
	for (int i = 0; i < kNumVoices; i++) {
		if (_voices[i].channel == channel && _voices[i].sustained)
			release(_voices[i]);
	}
}

void MidiDriver_YM2149::controlChange(byte channel, byte control, byte value) {
	Channel &ch = _channels[channel];

	switch (control) {
	case MIDI_CONTROLLER_VOLUME:
		ch.volume = value;
		break;
	case MIDI_CONTROLLER_EXPRESSION:
		ch.expression = value;
		break;
	case MIDI_CONTROLLER_SUSTAIN:
		ch.sustain = value >= 64;
		if (!ch.sustain)
			releaseSustained(channel);
		break;
	case MIDI_CONTROLLER_RPN_MSB:
		ch.rpn = (ch.rpn & 0x00FF) | (value << 8);
		break;
	case MIDI_CONTROLLER_RPN_LSB:
		ch.rpn = (ch.rpn & 0xFF00) | value;
		break;
	case MIDI_CONTROLLER_DATA_ENTRY_MSB:
		if (ch.rpn == MIDI_RPN_PITCH_BEND_SENSITIVITY)
			ch.pitchBendRange = MIN<byte>(value, 24);
		break;
	case MIDI_CONTROLLER_RESET_ALL_CONTROLLERS:
		resetControllers(channel);
		break;
	case MIDI_CONTROLLER_ALL_SOUND_OFF:
		for (int i = 0; i < kNumVoices; i++) {
			if (_voices[i].channel == channel)
				_voices[i].channel = -1;
		}
		break;
	case MIDI_CONTROLLER_ALL_NOTES_OFF:
		for (int i = 0; i < kNumVoices; i++) {
			if (_voices[i].channel == channel && !_voices[i].isDrum())
				release(_voices[i]);
		}
		break;
	default:
		break;
	}
}

void MidiDriver_YM2149::resetControllers(byte channel) {
	Channel &ch = _channels[channel];
	ch.expression = MIDI_EXPRESSION_DEFAULT;
	ch.pitchBend = 0;
	ch.pitchBendRange = GM_PITCH_BEND_SENSITIVITY_DEFAULT;
	ch.sustain = false;
	ch.rpn = MIDI_RPN_NULL;
	releaseSustained(channel);
}

int MidiDriver_YM2149::baseLevel(byte channel, byte velocity) const {
	const Channel &ch = _channels[channel];
	const uint32 x = velocity * ch.volume * ch.expression;

	int level = 0;
	while (level < kMaxLevel && x >= _levelThresholds[level])
		level++;
	return level;
}

uint16 MidiDriver_YM2149::period(int pitch) const {
	pitch = CLIP(pitch, 0, 127 * 64);
	uint32 p = ((_periods[pitch % kOctave] >> (pitch / kOctave)) + 8) >> 4;
	while (p > 0xFFF)
		p >>= 1;
	return MAX<uint32>(p, 1);
}

void MidiDriver_YM2149::onTimer() {
	if (_timerProc)
		_timerProc(_timerParam);

	Common::StackLock lock(_mutex);
	_ticks++;
	updateVoices();
	writeRegisters();
}

void MidiDriver_YM2149::updateVoices() {
	for (int i = 0; i < kNumVoices; i++) {
		Voice &v = _voices[i];
		if (v.channel < 0)
			continue;

		const Envelope &env = kFamilyEnvelopes[_channels[v.channel].program >> 3];
		switch (v.stage) {
		case kStageAttack:
			v.att -= env.attack * 256 / kTimerHz;
			if (v.att <= 0) {
				v.att = 0;
				v.stage = kStageDecay;
			}
			break;
		case kStageDecay:
			v.att += env.decay * 256 / kTimerHz;
			if (v.att >= env.sustain << 8) {
				v.att = env.sustain << 8;
				v.stage = kStageSustain;
			}
			break;
		case kStageSustain:
			break;
		case kStageRelease:
			v.att += (v.isDrum() ? v.drum.decay : env.release) * 256 / kTimerHz;
			break;
		}

		if (v.isDrum() && v.drum.sweep)
			v.pitch = MAX(v.pitch - v.drum.sweep * 64, 24 * 64);

		v.level = MAX(baseLevel(v.channel, v.velocity) - (v.att >> 8), 0);
		if (!v.level && v.stage != kStageAttack)
			v.channel = -1;
	}
}

void MidiDriver_YM2149::writeRegisters() {
	int regs[ARRAYSIZE(_regs)];
	memcpy(regs, _regs, sizeof(regs));

	byte mixer = 0x3F;
	for (int i = 0; i < kNumVoices; i++) {
		const Voice &v = _voices[i];
		regs[8 + i] = 0;
		if (v.channel < 0)
			continue;

		if (!v.isDrum() || v.drum.note) {
			const Channel &ch = _channels[v.channel];
			const uint16 p = period(v.isDrum() ? v.pitch
				: v.note * 64 + ch.pitchBend * ch.pitchBendRange * 64 / MIDI_PITCH_BEND_DEFAULT);
			regs[i * 2] = p & 0xFF;
			regs[i * 2 + 1] = p >> 8;
			mixer &= ~(1 << i);
		}
		if (v.isDrum() && v.drum.noise) {
			regs[6] = v.drum.noise;
			mixer &= ~(8 << i);
		}
		regs[8 + i] = v.level;
	}
	regs[7] = mixer;

	for (uint i = 0; i < ARRAYSIZE(_regs); i++) {
		if (regs[i] != _regs[i]) {
			_chip->writeReg(i, regs[i]);
			_regs[i] = regs[i];
		}
	}
}

class YM2149MidiMusicPlugin : public MusicPluginObject {
public:
	const char *getName() const override {
		return _s("YM2149 MIDI");
	}

	const char *getId() const override {
		return "ym2149";
	}

	MusicDevices getDevices() const override;
	Common::Error createInstance(MidiDriver **mididriver, MidiDriver::DeviceHandle = 0) const override;
};

MusicDevices YM2149MidiMusicPlugin::getDevices() const {
	MusicDevices devices;
	devices.push_back(MusicDevice(this, "", MT_GM));
	return devices;
}

Common::Error YM2149MidiMusicPlugin::createInstance(MidiDriver **mididriver, MidiDriver::DeviceHandle) const {
	*mididriver = new MidiDriver_YM2149();
	return Common::kNoError;
}

//#if PLUGIN_ENABLED_DYNAMIC(YM2149MIDI)
	//REGISTER_PLUGIN_DYNAMIC(YM2149MIDI, PLUGIN_TYPE_MUSIC, YM2149MidiMusicPlugin);
//#else
	REGISTER_PLUGIN_STATIC(YM2149MIDI, PLUGIN_TYPE_MUSIC, YM2149MidiMusicPlugin);
//#endif

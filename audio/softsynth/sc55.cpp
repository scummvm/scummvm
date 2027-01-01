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

// Adapted from the MT-32 code.

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#ifdef USE_EMUSC

#include <cmath>

#include <emusc/synth.h>

#include "common/scummsys.h"
#include "common/archive.h"
#include "common/config-manager.h"
#include "common/debug.h"
#include "common/error.h"
#include "common/system.h"
#include "common/textconsole.h"
#include "common/translation.h"
#include "common/util.h"
#include "audio/mpu401.h"
#include "audio/musicplugin.h"
#include "audio/softsynth/emumidi.h"

class MidiDriver_SC55 : public MidiDriver_Emulated {
private:
	MidiChannel_MPU401 _midiChannels[16];
	uint16 _channelMask;
	Common::ScopedPtr<EmuSC::ControlRom> _controlRom;
	Common::ScopedPtr<EmuSC::WaveRom> _waveRom;
	Common::ScopedPtr<EmuSC::Synth> _synth;
	uint _outputRate;
	float _gain;
	Common::Mutex _mutex;

protected:
	void generateSamples(int16 *buf, int len) override;

public:
	MidiDriver_SC55(Audio::Mixer *mixer);
	virtual ~MidiDriver_SC55();

	int open() override;
	void close() override;
	void send(uint32 b) override;
	void sysEx(const byte *msg, uint16 length) override;

	uint32 property(int prop, uint32 param) override;
	MidiChannel *allocateChannel() override;
	MidiChannel *getPercussionChannel() override;

	// AudioStream API
	bool isStereo() const override { return true; }
	int getRate() const override { return static_cast<int>(_outputRate); }
};

////////////////////////////////////////
//
// MidiDriver_SC55
//
////////////////////////////////////////

MidiDriver_SC55::MidiDriver_SC55(Audio::Mixer *mixer) : MidiDriver_Emulated(mixer) {
	_channelMask = 0xFFFF; // Permit all 16 channels by default
	uint i;
	for (i = 0; i < ARRAYSIZE(_midiChannels); ++i) {
		_midiChannels[i].init(this, i);
	}
	_outputRate = 0;
	_gain = 1.0f;
}

MidiDriver_SC55::~MidiDriver_SC55() {
	close();
}

static Common::String findRom(const char *name) {
	Common::Archive *container = nullptr;
	Common::ArchiveMemberPtr member = SearchMan.getMember(Common::Path(name), &container);
	if (!member) {
		return Common::String();
	}

	Common::FSDirectory *dir = dynamic_cast<Common::FSDirectory *>(container);
	if (!dir) {
		return Common::String();
	}

	Common::FSNode node = dir->getFSNode().getChild(member->getFileName());
	if (!node.exists()) {
		return Common::String();
	}

	return node.getPath().toString(Common::Path::kNativeSeparator);
}

int MidiDriver_SC55::open() {
	if (_isOpen)
		return MERR_ALREADY_OPEN;

	debug(4, "Initializing SC-55 Emulator");

	_outputRate = _mixer->getOutputRate();

	try {
		auto rom1 = findRom("sc55_rom1.bin");
		auto rom2 = findRom("sc55_rom2.bin");

		if (rom1.empty() || rom2.empty()) {
			warning("Couldn't find SC-55 code ROMs");
			return MERR_DEVICE_NOT_AVAILABLE;
		}

		_controlRom.reset(new EmuSC::ControlRom(rom2.c_str(), rom1.c_str()));

		std::vector<std::string> wavepaths;
		for (const auto &rom : {"sc55_waverom1.bin", "sc55_waverom2.bin", "sc55_waverom3.bin" }) {
			auto waverom = findRom(rom);
			if (waverom.empty()) {
				warning("Couldn't find SC-55 wave ROMs");
				return MERR_DEVICE_NOT_AVAILABLE;
			}
			wavepaths.push_back(waverom.c_str());
		}

		_waveRom.reset(new EmuSC::WaveRom(wavepaths, *_controlRom));

		_synth.reset(new EmuSC::Synth(*_controlRom, *_waveRom, EmuSC::Synth::SoundMap::GS));
		_synth->set_audio_format(_outputRate, 2);
	} catch (const std::string &s) {
		warning("Couldn't initialize SC-55: %s", s.c_str());
		return MERR_DEVICE_NOT_AVAILABLE;
	}

	_gain = ConfMan.getInt("midi_gain") / 100.0f;

	MidiDriver_Emulated::open();

	_mixer->playStream(Audio::Mixer::kPlainSoundType, &_mixerSoundHandle, this, -1, Audio::Mixer::kMaxChannelVolume, 0, DisposeAfterUse::NO, true);

	return 0;
}

void MidiDriver_SC55::send(uint32 b) {
	midiDriverCommonSend(b);

	Common::StackLock lock(_mutex);
	if (_synth) {
		_synth->midi_input(b & 0xff, (b >> 8) & 0xff, (b >> 16) & 0xff);
	}
}

void MidiDriver_SC55::sysEx(const byte *msg, uint16 length) {
	midiDriverCommonSysEx(msg, length);

	// Roland SC-55 messages are always at least 9 bytes (not counting the
	// framing), and per sysEx() documentation, sysex messages can be no longer
	// than 268 bytes.
	if (length < 9 || length > 268) {
		return;
	}

	byte buf[270];

	buf[0] = 0xf0;
	memcpy(&buf[1], msg, length);
	buf[length + 1] = 0xf7;

	Common::StackLock lock(_mutex);
	if (_synth) {
		_synth->midi_input_sysex(&buf[0], length + 2);
	}
}

void MidiDriver_SC55::close() {
	if (!_isOpen)
		return;
	_isOpen = false;

	// Detach the mixer callback handler
	_mixer->stopHandle(_mixerSoundHandle);

	Common::StackLock lock(_mutex);
	_synth.reset();
	_waveRom.reset();
	_controlRom.reset();
}

// Convert a float sample to int16, first clipping to [-1.0, 1.0].
// NaN goes to 0.
static inline int16 floatToInt16(float x) {
	if (std::isnan(x)) {
		return 0.0f;
	}

	return static_cast<int16>(CLIP(x, -1.0f, 1.0f) * 32767.0f);
}

void MidiDriver_SC55::generateSamples(int16 *data, int len) {
	Common::StackLock lock(_mutex);
	if (!_synth) {
		memset(data, 0, len * 2UL * sizeof(*data));
		return;
	}

	for (int i = 0; i < len; i++) {
		float l, r;
		_synth->get_next_frame(l, r);
		*data++ = floatToInt16(l * _gain);
		*data++ = floatToInt16(r * _gain);
	}
}

uint32 MidiDriver_SC55::property(int prop, uint32 param) {
	switch (prop) {
	case PROP_CHANNEL_MASK:
		_channelMask = param & 0xFFFF;
		return 1;
	default:
		break;
	}

	return 0;
}

MidiChannel *MidiDriver_SC55::allocateChannel() {
	MidiChannel_MPU401 *chan;
	uint i;

	for (i = 0; i < ARRAYSIZE(_midiChannels); ++i) {
		if (i == 9 || !(_channelMask & (1 << i)))
			continue;
		chan = &_midiChannels[i];
		if (chan->allocate()) {
			return chan;
		}
	}
	return nullptr;
}

MidiChannel *MidiDriver_SC55::getPercussionChannel() {
	return &_midiChannels[9];
}

// Plugin interface

class SC55EmuMusicPlugin : public MusicPluginObject {
public:
	const char *getName() const override {
		return _s("SC-55 emulator");
	}

	const char *getId() const override {
		return "sc55";
	}

	MusicDevices getDevices() const override;
	bool checkDevice(MidiDriver::DeviceHandle, int flags, bool quiet) const override;
	Common::Error createInstance(MidiDriver **mididriver, MidiDriver::DeviceHandle = 0) const override;
};

MusicDevices SC55EmuMusicPlugin::getDevices() const {
	MusicDevices devices;
	devices.push_back(MusicDevice(this, "", MT_GM));
	return devices;
}

bool SC55EmuMusicPlugin::checkDevice(MidiDriver::DeviceHandle, int flags, bool quiet) const {
	const Common::Array<Common::String> roms = {
		"sc55_rom1.bin",
		"sc55_rom2.bin",
		"sc55_waverom1.bin",
		"sc55_waverom2.bin",
		"sc55_waverom3.bin",
	};

	for (const auto &rom : roms) {
		if (findRom(rom.c_str()).empty()) {
			if (!quiet) {
				warning("The SC-55 emulator requires the following files (not bundled with ScummVM):\n sc55_rom1.bin, sc55_rom2.bin, sc55_waverom1.bin, sc55_waverom2.bin, sc55_waverom3.bin");
			}
			return false;
		}
	}

	return true;
}

Common::Error SC55EmuMusicPlugin::createInstance(MidiDriver **mididriver, MidiDriver::DeviceHandle) const {
	*mididriver = new MidiDriver_SC55(g_system->getMixer());

	return Common::kNoError;
}

REGISTER_PLUGIN_STATIC(SC55, PLUGIN_TYPE_MUSIC, SC55EmuMusicPlugin);

#endif

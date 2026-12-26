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

#include "common/textconsole.h"

#include "topgun/games/mol/waveplay.h"

namespace Topgun {

enum {
	kWavePlayFunctionInitWavePlay,
	kWavePlayFunctionDeInitWavePlay,
	kWavePlayFunctionLoadWave,
	kWavePlayFunctionLoadWaveFile,
	kWavePlayFunctionUnloadWave,
	kWavePlayFunctionUnloadWaveFile,
	kWavePlayFunctionPlayWave,
	kWavePlayFunctionPlayWaveFile,
	kWavePlayFunctionStopWave,
	kWavePlayFunctionStopWaveIdx,
	kWavePlayFunctionGetVolume,
	kWavePlayFunctionGetVolumeIdx,
	kWavePlayFunctionSetVolume,
	kWavePlayFunctionSetVolumeIdx,
	kWavePlayFunctionGetPan,
	kWavePlayFunctionGetPanIdx,
	kWavePlayFunctionSetPan,
	kWavePlayFunctionSetPanIdx,
	kWavePlayFunctionGetFormatPrimary,
	kWavePlayFunctionSetFormatPrimary,
	kWavePlayFunctionGetFormat,
	kWavePlayFunctionGetFrequency,
	kWavePlayFunctionGetFrequencyIdx,
	kWavePlayFunctionSetFrequency,
	kWavePlayFunctionSetFrequencyIdx,
	kWavePlayFunctionGetObject,
	kWavePlayFunctionGetMaxBuffers,
	kWavePlayFunctionSetMaxBuffers,
	kWavePlayFunctionPauseAudio,
	kWavePlayFunctionCheckCDIdentity,
	kWavePlayFunctionPlayCDTrack,
	kWavePlayFunctionStopCDTrack,
	kWavePlayFunctionNumCDTracks,
	kWavePlayFunctionCDTrackLen,
	kWavePlayFunctionGetCDVolume,
	kWavePlayFunctionSetCDVolume
};

static const char *const kWavePlayFunctionNames[kWavePlayFunctionCount] = {
	"DSInitWavePlay",
	"DSDeInitWavePlay",
	"DSLoadWave",
	"DSLoadWaveFile",
	"DSUnloadWave",
	"DSUnloadWaveFile",
	"DSPlayWave",
	"DSPlayWaveFile",
	"DSStopWave",
	"DSStopWaveIdx",
	"DSGetVolume",
	"DSGetVolumeIdx",
	"DSSetVolume",
	"DSSetVolumeIdx",
	"DSGetPan",
	"DSGetPanIdx",
	"DSSetPan",
	"DSSetPanIdx",
	"DSGetFormatPrimary",
	"DSSetFormatPrimary",
	"DSGetFormat",
	"DSGetFrequency",
	"DSGetFrequencyIdx",
	"DSSetFrequency",
	"DSSetFrequencyIdx",
	"DSGetObject",
	"DSGetMaxBuffers",
	"DSSetMaxBuffers",
	"DSPauseAudio",
	"DSCheckCDIdentity",
	"DSPlayCDTrack",
	"DSStopCDTrack",
	"DSNumCDTracks",
	"DSCDTrackLen",
	"DSGetCDVolume",
	"DSSetCDVolume"
};

WavePlayPlugin::WavePlayPlugin(PluginServices32 *host) : _host(host) {
}

WavePlayPlugin::~WavePlayPlugin() {
	freeContext();
}

bool WavePlayPlugin::init() {
	_context = new WavePlayContext();

	if (!initContext()) {
		freeContext();
		return false;
	}

	_hasTickCallback = true;

	return true;
}

void WavePlayPlugin::free() {
	_hasTickCallback = false;

	freeContext();
}

int WavePlayPlugin::findFunction(const Common::String &name) const {
	for (int i = 0; i < kWavePlayFunctionCount; i++) {
		if (name == kWavePlayFunctionNames[i])
			return i;
	}

	return -1;
}

int32 WavePlayPlugin::callFunction(int function, const int32 *arguments, uint32 count) {
	if (function < 0 || function >= kWavePlayFunctionCount) {
		warning("WavePlayPlugin::callFunction(): invalid function %d", function);
		return 0;
	}

	if (!_context) {
		warning("WavePlayPlugin::callFunction(): the function '%s' is called without a context", kWavePlayFunctionNames[function]);
		return 0;
	}

	uint32 expected = 0;
	switch (function) {
	case kWavePlayFunctionLoadWaveFile:
	case kWavePlayFunctionUnloadWave:
	case kWavePlayFunctionUnloadWaveFile:
	case kWavePlayFunctionStopWave:
	case kWavePlayFunctionStopWaveIdx:
	case kWavePlayFunctionGetVolume:
	case kWavePlayFunctionGetVolumeIdx:
	case kWavePlayFunctionGetPan:
	case kWavePlayFunctionGetPanIdx:
	case kWavePlayFunctionGetFrequency:
	case kWavePlayFunctionGetFrequencyIdx:
	case kWavePlayFunctionSetMaxBuffers:
	case kWavePlayFunctionPauseAudio:
	case kWavePlayFunctionCDTrackLen:
	case kWavePlayFunctionSetCDVolume:
		expected = 1;
		break;
	case kWavePlayFunctionLoadWave:
	case kWavePlayFunctionSetVolume:
	case kWavePlayFunctionSetVolumeIdx:
	case kWavePlayFunctionSetPan:
	case kWavePlayFunctionSetPanIdx:
	case kWavePlayFunctionSetFrequency:
	case kWavePlayFunctionSetFrequencyIdx:
	case kWavePlayFunctionCheckCDIdentity:
	case kWavePlayFunctionPlayCDTrack:
		expected = 2;
		break;
	case kWavePlayFunctionGetFormatPrimary:
	case kWavePlayFunctionSetFormatPrimary:
		expected = 3;
		break;
	case kWavePlayFunctionGetFormat:
		expected = 4;
		break;
	case kWavePlayFunctionPlayWaveFile:
		expected = 7;
		break;
	case kWavePlayFunctionPlayWave:
		expected = 9;
		break;
	}

	if (count < expected)
		warning("WavePlayPlugin::callFunction(): function %d expects %u arguments, got %u", function, expected, count);

	int32 values[kWavePlayMaxArguments];
	for (uint32 i = 0; i < kWavePlayMaxArguments; i++)
		values[i] = (i < count) ? arguments[i] : 0;

	switch (function) {
	case kWavePlayFunctionInitWavePlay:
		return scriptInitWavePlay();
	case kWavePlayFunctionDeInitWavePlay:
		return scriptDeInitWavePlay();
	case kWavePlayFunctionLoadWave:
		return scriptLoadWave(values[0], values[1]);
	case kWavePlayFunctionLoadWaveFile:
		return scriptLoadWaveFile(values[0]);
	case kWavePlayFunctionUnloadWave:
		return scriptUnloadWave(values[0]);
	case kWavePlayFunctionUnloadWaveFile:
		return scriptUnloadWaveFile(values[0]);
	case kWavePlayFunctionPlayWave:
		return scriptPlayWave(values[0], values[1], values[2], values[3], values[4], values[5], values[6], values[7], values[8]);
	case kWavePlayFunctionPlayWaveFile:
		return scriptPlayWaveFile(values[0], values[1], values[2], values[3], values[4], values[5], values[6]);
	case kWavePlayFunctionStopWave:
		return scriptStopWave(values[0]);
	case kWavePlayFunctionStopWaveIdx:
		return scriptStopWaveIndex(values[0]);
	case kWavePlayFunctionGetVolume:
		return scriptGetVolume(values[0]);
	case kWavePlayFunctionGetVolumeIdx:
		return scriptGetVolumeIndex(values[0]);
	case kWavePlayFunctionSetVolume:
		return scriptSetVolume(values[0], values[1]);
	case kWavePlayFunctionSetVolumeIdx:
		return scriptSetVolumeIndex(values[0], values[1]);
	case kWavePlayFunctionGetPan:
		return scriptGetPan(values[0]);
	case kWavePlayFunctionGetPanIdx:
		return scriptGetPanIndex(values[0]);
	case kWavePlayFunctionSetPan:
		return scriptSetPan(values[0], values[1]);
	case kWavePlayFunctionSetPanIdx:
		return scriptSetPanIndex(values[0], values[1]);
	case kWavePlayFunctionGetFormatPrimary:
		return scriptGetFormatPrimary(values[0], values[1], values[2]);
	case kWavePlayFunctionSetFormatPrimary:
		return scriptSetFormatPrimary(values[0], values[1], values[2]);
	case kWavePlayFunctionGetFormat:
		return scriptGetFormat(values[0], values[1], values[2], values[3]);
	case kWavePlayFunctionGetFrequency:
		return scriptGetFrequency(values[0]);
	case kWavePlayFunctionGetFrequencyIdx:
		return scriptGetFrequencyIndex(values[0]);
	case kWavePlayFunctionSetFrequency:
		return scriptSetFrequency(values[0], values[1]);
	case kWavePlayFunctionSetFrequencyIdx:
		return scriptSetFrequencyIndex(values[0], values[1]);
	case kWavePlayFunctionGetObject:
		return scriptGetObject();
	case kWavePlayFunctionGetMaxBuffers:
		return scriptGetMaxBuffers();
	case kWavePlayFunctionSetMaxBuffers:
		return scriptSetMaxBuffers(values[0]);
	case kWavePlayFunctionPauseAudio:
		return scriptPauseAudio(values[0], values[1]);
	case kWavePlayFunctionCheckCDIdentity:
		return scriptCheckCDIdentity(values[0], values[1]);
	case kWavePlayFunctionPlayCDTrack:
		return scriptPlayCDTrack(values[0], values[1]);
	case kWavePlayFunctionStopCDTrack:
		return scriptStopCDTrack();
	case kWavePlayFunctionNumCDTracks:
		return scriptNumCDTracks();
	case kWavePlayFunctionCDTrackLen:
		return scriptCDTrackLen(values[0]);
	case kWavePlayFunctionGetCDVolume:
		return scriptGetCDVolume();
	case kWavePlayFunctionSetCDVolume:
		return scriptSetCDVolume(values[0]);
	}

	warning("WavePlayPlugin::callFunction(): the function '%s' is not implemented", kWavePlayFunctionNames[function]);
	return 0;
}

bool WavePlayPlugin::initContext() {
	_context->maxBuffers = kWavePlayMaxBuffers;

	return true;
}

void WavePlayPlugin::freeContext() {
	if (!_context)
		return;

	for (uint32 i = 0; i < kWavePlayMaxBuffers; i++) {
		WaveSlot &slot = _context->slots[i];

		if (slot.buffer) {
			slot.buffer->stop();
			delete slot.buffer;
			slot.buffer = nullptr;
		}

		slot = WaveSlot();
	}

	for (uint32 i = 0; i < _context->waves.size(); i++) {
		if (_context->waves[i].fileHandle != 0)
			_host->mmioClose(_context->waves[i].fileHandle);
	}

	_context->waves.clear();

	if (_context->sound) {
		if (_context->primary) {
			_context->primary->setVolume(_context->primaryVolume);
			_context->primary->setPan(_context->primaryPan);
			delete _context->primary;
			_context->primary = nullptr;
		}

		_context->sound->release();
		_context->sound = nullptr;
	}

	delete _context;
	_context = nullptr;
}

} // End of namespace Topgun

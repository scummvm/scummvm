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

#include "topgun/games/mol/waveplay.h"

namespace Topgun {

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
	"DSCDTrackLen"
};

WavePlayPlugin::WavePlayPlugin(PluginServices32 *host) : _host(host) {
}

WavePlayPlugin::~WavePlayPlugin() {
	delete _context;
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

int32 WavePlayPlugin::callFunction(int function, const int32 *, uint32) {
	if (function < 0 || function >= kWavePlayFunctionCount) {
		warning("WavePlayPlugin::callFunction(): invalid function %d", function);
		return 0;
	}

	warning("WavePlayPlugin::callFunction(): the function '%s' is not implemented", kWavePlayFunctionNames[function]);
	return 0;
}

void WavePlayPlugin::tick() {
	if (_context->paused != 0)
		return;

	uint32 now = g_system->getMillis();
	uint32 elapsed = now - _lastServiceTime;

	if (_lastServiceTime > now)
		elapsed = (uint32)0xFFFFFFFF - _lastServiceTime + now;

	if (elapsed < kWavePlayServiceInterval)
		return;

	_lastServiceTime = now;

	if (_context->cdLength != 0 || _context->cacheCount != 0 || _context->activeSlots != 0)
		warning("WavePlayPlugin::tick(): the function 'ServiceProc' is not implemented");
}

bool WavePlayPlugin::initContext() {
	_context->activeSlots = 0;
	_context->maxBuffers = kWavePlayMaxBuffers;

	return true;
}

void WavePlayPlugin::freeContext() {
	delete _context;
	_context = nullptr;
}

} // End of namespace Topgun

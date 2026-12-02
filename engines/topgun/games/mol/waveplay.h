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

#ifndef TOPGUN_GAMES_MOL_WAVEPLAY_H
#define TOPGUN_GAMES_MOL_WAVEPLAY_H

#include "common/scummsys.h"
#include "common/str.h"

#include "topgun/plugin.h"

namespace Topgun {

enum {
	kWavePlayFunctionCount = 34,
	kWavePlayMaxBuffers = 20,
	kWavePlayServiceInterval = 5
};

struct WavePlayContext {
	uint32 activeSlots = 0;
	uint32 maxBuffers = 0;
	int32 paused = 0;
	uint32 cdLength = 0;
	uint32 cacheCount = 0;
};

class WavePlayPlugin : public Plugin32 {
public:
	WavePlayPlugin(PluginServices32 *host);
	~WavePlayPlugin() override;

	bool init() override;
	void free() override;
	int findFunction(const Common::String &name) const override;
	int32 callFunction(int function, const int32 *arguments, uint32 count) override;
	void tick() override;

private:
	PluginServices32 *_host;
	WavePlayContext *_context = nullptr;
	uint32 _lastServiceTime = 0;

	// Lifecycle
	bool initContext();
	void freeContext();
};

} // End of namespace Topgun

#endif // TOPGUN_GAMES_MOL_WAVEPLAY_H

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

#include "base/plugins.h"
#include "engines/advancedDetector.h"

#include "lasthalf/detection.h"
#include "lasthalf/lasthalf.h"

namespace Lasthalf {

static const PlainGameDescriptor lasthalfGames[] = {
	{"lasthalf1", "The Last Half of Darkness"},
	{nullptr, nullptr}
};

static const LasthalfGameDescription gameDescriptions[] = {
	{
		{
			"lasthalf1",
			nullptr,
			AD_ENTRY1s("lasthalf.exe", "db61bef947c8df80116af8cc5d5649cd", 84224),
			Common::EN_ANY,
			Common::kPlatformDOS,
			ADGF_NO_FLAGS,
			GUIO0()
		},
		kGameTypeLasthalf
	},
	{ AD_TABLE_END_MARKER, kGameTypeLasthalf }
};

class LasthalfMetaEngineDetection : public AdvancedMetaEngineDetection<LasthalfGameDescription> {
public:
	LasthalfMetaEngineDetection() : AdvancedMetaEngineDetection(gameDescriptions, lasthalfGames) {
	}

	const char *getName() const override {
		return "lasthalf";
	}

	const char *getEngineName() const override {
		return "Last Half of Darkness";
	}

	const char *getOriginalCopyright() const override {
		return "The Last Half of Darkness (C) 1990 SoftLab Software Laboratories";
	}
};

} // End of namespace Lasthalf

REGISTER_PLUGIN_STATIC(LASTHALF_DETECTION, PLUGIN_TYPE_ENGINE_DETECTION, Lasthalf::LasthalfMetaEngineDetection);

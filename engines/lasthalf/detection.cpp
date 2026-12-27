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
	{"lasthalf1ega", "The Last Half of Darkness"},
	{nullptr, nullptr}
};

// Detection references ONLY .pix files: the exe and the other
// non-graphics files are not required by the engine and users may remove
// them. The VGA and EGA releases share every pix file except title.pix,
// room000.pix and room002.pix, whose md5s identify the variant (all
// other pix files are byte-identical between the releases). The EGA
// release also ships without the lasthaf1-5.pix border images; the
// engine renders those regions black (getPix() caches the failure), so
// they are deliberately not part of the detection entries.
static const LasthalfGameDescription gameDescriptions[] = {
	// VGA release
	{
		{
			"lasthalf1",
			"VGA",
			AD_ENTRY3s("title.pix", "ea313bf45ed5831aee452bdbc8124553", 18630,
			           "room000.pix", "c9bc6e3bc7ab1a0eae7c05e11203f160", 30007,
			           "room002.pix", "e5b86048d74042179cf1312efb66daa5", 30007),
			Common::EN_ANY,
			Common::kPlatformDOS,
			ADGF_NO_FLAGS,
			GUIO0()
		},
		kGameTypeLasthalf
	},
	// EGA release
	{
		{
			"lasthalf1ega",
			"EGA",
			AD_ENTRY3s("title.pix", "7885a6b336863c6267b96bfae8305009", 14846,
			           "room000.pix", "15ea0bd289a8405c15d73bc215f11ef6", 25644,
			           "room002.pix", "e4dabfa8566fa91312ec7263d507177a", 25208),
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
		// Hash whole files instead of the base default of the first 5000
		// bytes: the detection table below then matches plain md5sum
		// output, and the pix files are small enough that full hashing is
		// cheap.
		_md5Bytes = 0;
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

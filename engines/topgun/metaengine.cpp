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

#include "common/config-manager.h"
#include "common/translation.h"

#include "topgun/detection.h"
#include "topgun/keymapper_tables.h"
#include "topgun/metaengine.h"
#include "topgun/topgun_v1_0.h"
#include "topgun/topgun_v1_1.h"
#include "topgun/topgun_v1_2.h"
#include "topgun/topgun_v1_2_4.h"
#include "topgun/topgun_v2_0.h"
#include "topgun/tunes_player.h"

namespace Topgun {

static const ADExtraGuiOptionsMap optionsList[] = {
	{
		GAMEOPTION_SCREEN_800X600,
		{
			_s("Run the game at 800x600"),
			_s("Use a screen of 800x600 pixels instead of 640x480"),
			"screen_800x600",
			false,
			0,
			0
		}
	},
	{
		GAMEOPTION_HIGH_BIT_DEPTH,
		{
			_s("Use a true color (32-bit) display"),
			_s("Use a 32-bit screen instead of a 256-color palette: scene changes become box wipes instead of fades, and videos show their exact colors."),
			"high_bit_depth",
			false,
			0,
			0
		}
	},
	{
		GAMEOPTION_DISABLE_FADES,
		{
			_s("Disable fades between scenes"),
			_s("Change scenes at once, without the fades and wipes of the original game"),
			"disable_fades",
			false,
			0,
			0
		}
	},
	{
		GAMEOPTION_MAXIMIZED_WINDOW,
		{
			_s("Play in a maximized window"),
			_s("Show the resizable window of the game maximized on an 800x600 screen instead of at its small size"),
			"maximized_window",
			false,
			0,
			0
		}
	},
	{
		GAMEOPTION_SMACKER_SCANLINES,
		{
			_s("Reproduce the original video scanlines"),
			_s("Leave every other row of the videos black, as the original does, instead of doubling every row"),
			"smacker_scanlines",
			false,
			0,
			0
		}
	},
	AD_EXTRA_GUI_OPTIONS_TERMINATOR
};

} // End of namespace Topgun

const char *TopgunMetaEngine::getName() const {
	return "topgun";
}

const ADExtraGuiOptionsMap *TopgunMetaEngine::getAdvancedExtraGuiOptions() const {
	return Topgun::optionsList;
}

Common::Error TopgunMetaEngine::createInstance(OSystem *syst, Engine **engine, const Topgun::TopgunGameDescription *desc) const {
	switch (desc->engineClass) {
	case Topgun::kEngineV1_0:
		*engine = new Topgun::TopgunEngine_v1_0(syst, &desc->desc, desc->version);
		break;
	case Topgun::kEngineV1_1:
		*engine = new Topgun::TopgunEngine_v1_1(syst, &desc->desc, desc->version);
		break;
	case Topgun::kEngineV1_2:
		*engine = new Topgun::TopgunEngine_v1_2(syst, &desc->desc, desc->version);
		break;
	case Topgun::kEngineV1_2_4:
		*engine = new Topgun::TopgunEngine_v1_2_4(syst, &desc->desc, desc->version);
		break;
	case Topgun::kEngineV2_0:
		*engine = new Topgun::TopgunEngine_v2_0(syst, &desc->desc, desc->version);
		break;
	case Topgun::kEngineTunesPlayer:
		*engine = new Topgun::TunesPlayerEngine(syst, &desc->desc);
		break;
	default:
		return Common::kUnsupportedGameidError;
	}

	return Common::kNoError;
}

Common::Array<Common::Keymap *> TopgunMetaEngine::initKeymaps(const char *target) const {
	Common::String gameId = ConfMan.get("gameid", target);
	Common::String language = ConfMan.get("language", target);

	return Topgun::getTopgunKeymaps(target, gameId, language);
}

bool TopgunMetaEngine::hasFeature(MetaEngineFeature f) const {
	return checkExtendedSaves(f) ||
		(f == kSupportsLoadingDuringStartup);
}

#if PLUGIN_ENABLED_DYNAMIC(TOPGUN)
REGISTER_PLUGIN_DYNAMIC(TOPGUN, PLUGIN_TYPE_ENGINE, TopgunMetaEngine);
#else
REGISTER_PLUGIN_STATIC(TOPGUN, PLUGIN_TYPE_ENGINE, TopgunMetaEngine);
#endif

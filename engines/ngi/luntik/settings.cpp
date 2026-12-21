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
#include "common/textconsole.h"

#include "ngi/ngi.h"
#include "ngi/adv/popovich/framework.h"
#include "ngi/luntik/settings.h"

namespace NGI {

namespace Luntik {

uint32 g_levelFlags = 0;
int g_currentPlayer = 0;
int g_musicVolume = 0;

// SQUALL_Channel_SetVolume 10005570, table filled in SQUALL_Init 10003280: 0..100 to the mixer
static int squallVolumeToMixer(int volume) {
	static int table[101];
	static bool filled = false;

	if (!filled) {
		table[0] = 0;

		for (int i = 1; i < 100; i++) {
			// the table of Squall is in hundredths of dB (DirectSound), the mixer wants an amplitude
			const int hundredthsDb = static_cast<int>(log10(i * 0.0089999996 + 0.1) * 10000);

			table[i] = static_cast<int>(255 * pow(10.0, hundredthsDb / 2000.0) + 0.5);
		}

		table[100] = 255;
		filled = true;
	}

	return table[volume];
}

// musSetVolume (408B30): a1 is kept, Squall gets 2 * a1 and rejects more than 100 (nothing changes)
bool musSetVolume(int volume) {
	// the original tests only that the music is enabled, the mixer call tells that
	const int channels = 2 * volume;
	const int mixer = channels >= 0 && channels <= 100 ? squallVolumeToMixer(channels) : g_ngi->_musicVolume;
	const bool enabled = Popovich::setMusicVolume(mixer);

	if (!enabled) {
		debug(1, "musSetVolume: cannot execute, music is disabled");
		return false;
	}

	g_musicVolume = volume;

	return true;
}

// musGetVolume (408B70)
int musGetVolume() {
	return g_musicVolume;
}

// settings_getLevelsValueName (406A00): "Player 00 levels" ... "Player 05 levels"
const char *settings_getLevelsValueName() {
	static char name[32];

	snprintf(name, sizeof(name), "Player %02d levels", g_currentPlayer);

	return name;
}

// ConfMan key of the mask of the current player
static Common::String levelsKey() {
	return Common::String::format("luntik_levels_%d", g_currentPlayer);
}

// settings_storeLevelFlags (406A60)
void settings_storeLevelFlags() {
	ConfMan.setInt(levelsKey(), static_cast<int>(g_levelFlags));
	debug(1, "Current level flags saved, value = %u", g_levelFlags);
}

// settings_loadLevelFlags (406B40): not found is 0
void settings_loadLevelFlags() {
	g_levelFlags = ConfMan.hasKey(levelsKey()) ? static_cast<uint32>(ConfMan.getInt(levelsKey())) : 0;
}

// settings_saveLevelFlags (406C30)
void settings_saveLevelFlags() {
	settings_storeLevelFlags();
	ConfMan.flushToDisk();
}

// settings_reloadLevelFlags (406C60)
void settings_reloadLevelFlags() {
	settings_loadLevelFlags();
}

// settings_loadFromRegistry (406340): the music volume is always 45 and the subtitles are off
// afterwards
void settings_loadFromRegistry() {
	g_ngi->_sfxVolume = ConfMan.hasKey("sfx_volume") ? ConfMan.getInt("sfx_volume") * 3000 / 255 - 3000 : 0;

	if (ConfMan.hasKey("luntik_music_volume"))
		musSetVolume(ConfMan.getInt("luntik_music_volume"));

	musSetVolume(45);

	Popovich::settings_setDetailLevel(ConfMan.hasKey("detail_level") ? ConfMan.getInt("detail_level") : 2);

	if (ConfMan.hasKey("subtitles"))
		Popovich::settings_setShowSubtitles(ConfMan.getBool("subtitles"));

	Popovich::settings_setShowSubtitles(0);

	g_currentPlayer = ConfMan.hasKey("luntik_player") ? CLIP(ConfMan.getInt("luntik_player"), 0, kPlayerCount - 1) : 0;

	settings_loadLevelFlags();
}

// settings_storeToRegistry (406690)
void settings_storeToRegistry() {
	ConfMan.setInt("sfx_volume", CLIP((g_ngi->_sfxVolume + 3000) * 255 / 3000, 0, 255));
	ConfMan.setInt("detail_level", Popovich::settings_getDetailLevel());
	ConfMan.setBool("subtitles", Popovich::settings_getShowSubtitles() != 0);
	ConfMan.setInt("luntik_music_volume", musGetVolume());
	ConfMan.setInt("luntik_player", g_currentPlayer);

	settings_storeLevelFlags();
	ConfMan.flushToDisk();
}

} // End of namespace Luntik

} // End of namespace NGI

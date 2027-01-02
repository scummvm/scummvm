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
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 *
 */

#ifndef CBLOOD_PLANET_WINDOW_H
#define CBLOOD_PLANET_WINDOW_H

#include "cblood/screen.h"
#include "cblood/upcom_panel.h"

namespace Common {
class Serializer;
}

namespace CBlood {

class PlanetWindow : private ScreenContext {
public:
	PlanetWindow(const ScreenContext &context, const GameOptions &options)
		: ScreenContext(context), _options(options) {}

	void drawWindowStrips(uint32 table);
	void backupFlightBackground();
	void restoreFlightBackground();
	void restoreUpcomEntry();
	void restoreUpcomReply();
	void patchTeleport();
	void prepareReturn(bool keepOorxx);
	void syncBackup(Common::Serializer &s);

private:
	const GameOptions &_options;
	byte _flightBackup[UpcomPanel::kBackupRows * UpcomPanel::kBackupPitch];
	byte _flightBackupTail[UpcomPanel::kBackupPitch] = {};
};

} // namespace CBlood

#endif

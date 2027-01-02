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

#include "cblood/planet_window.h"
#include "cblood/screen_controller.h"
#include "common/serializer.h"

namespace CBlood {

void PlanetWindow::drawWindowStrips(uint32 table) {
	auto publish = [this](uint offset, uint columns, uint frame) {
		_panel.queueFlightStrip(offset, columns, frame);
		if (frame != Resources::kFinalStrip)
			_panel.frameWait = 0;
	};

	if (!Planar::drawStrips(_host, _resources, _renderer.screen, table, _options.originalTiming(), publish))
		error("CBlood: invalid window strip");
}

void PlanetWindow::backupFlightBackground() {
	const byte *window = _renderer.screen + UpcomPanel::kWindowStart;
	for (uint row = 0; row < UpcomPanel::kBackupRows; ++row)
		memcpy(_flightBackup + row * UpcomPanel::kBackupPitch, window + row * Planar::kPitch, UpcomPanel::kBackupPitch);

	if (!_options.originalTiming())
		drawWindowStrips(Resources::kFlightStrips);
}

void PlanetWindow::restoreFlightBackground() {
	UpcomPanel::restore(_renderer.screen, _flightBackup, UpcomPanel::kWindowStart, 0,
			UpcomPanel::kWindowGroups, UpcomPanel::kBackupRows);
}

void PlanetWindow::restoreUpcomEntry() {
	if (!UpcomPanel::restoreEntry(_renderer.screen, sizeof(_renderer.screen), _flightBackup, sizeof(_flightBackup),
				_flightBackupTail, sizeof(_flightBackupTail)))
		error("CBlood: invalid UPCOM entry background");
}

void PlanetWindow::restoreUpcomReply() {
	UpcomPanel::restore(_renderer.screen, _flightBackup, UpcomPanel::kWindowStart, 0,
			UpcomPanel::kWindowGroups, UpcomPanel::kReplyRows);
}

void PlanetWindow::patchTeleport() {
	if (!UpcomPanel::patchTeleport(
				_flightBackup, sizeof(_flightBackup), _renderer.cockpit, sizeof(_renderer.cockpit)))
		error("CBlood: invalid teleport background");
}

void PlanetWindow::prepareReturn(bool keepOorxx) {
	if (!keepOorxx) {
		if (_resources.bloodM.size() < Atari::kCockpitPatch + UpcomPanel::kExitPatchBytes ||
				!UpcomPanel::patchExit(_flightBackup, sizeof(_flightBackup), &_resources.bloodM[Atari::kCockpitPatch],
						_resources.bloodM.size() - Atari::kCockpitPatch))
			error("CBlood: invalid contact return image");
	}

	memcpy(_renderer.backup + Planar::kWindowTop, _flightBackup, Planar::kBackupBytes);
}

void PlanetWindow::syncBackup(Common::Serializer &s) {
	s.syncBytes(_flightBackup, sizeof(_flightBackup));
}

} // namespace CBlood

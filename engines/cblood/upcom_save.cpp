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

#include "cblood/native_save.h"
#include "cblood/screen_controller.h"
#include "common/serializer.h"

namespace CBlood {

void UpcomController::restoreAssets(const byte *workspace) {
	static_assert(sizeof(_iconData) >= UpcomVocabulary::kStatusEnd, "UPCOM icon storage too small");
	if (_iconsReady)
		UpcomVocabulary::restoreStatus(_iconData, NativeSave::Runtime(_state.nativeSaveState).wordStatus());

	memcpy(_animationData, workspace, NativeSave::kFileSize);
}

bool UpcomController::checkLoadVisual(const byte *workspace) {
	const uint16 carried = NativeSave::Runtime(workspace + NativeSave::kRuntimeOffset).word(NativeSave::kPassenger);
	const bool ending = (int16)carried < 0;

	if (ending && !READ_BE_UINT16(workspace + NativeSave::kPackedOffset + Dialogue::kTargetOffset))
		return true;

	Common::Array<byte> file;

	if (_visualFile.empty() && (!_resources.loadFile("BLOOD_P", file, _host) || file.empty()))
		return false;

	const Common::Array<byte> &visual = file.empty() ? _visualFile : file;

	// Validate the command stream without drawing over the current game or advancing its RNG.
	Common::Array<byte> chunk(_animationData, sizeof(_animationData));
	memcpy(&chunk[0], workspace, NativeSave::kFileSize);
	UpcomVisual::Transfer transfer = {};

	if (ending) {
		byte tail[2];
		if (!_resources.readResourceChecked(Atari::kBloodPBase + visual.size(), tail, sizeof(tail)) ||
				!UpcomVisual::selectEnding(
						&visual[0], visual.size(), tail, sizeof(tail), &chunk[0], chunk.size(), transfer) ||
				!UpcomVisual::initializeCommands(&chunk[0], chunk.size(), transfer))
			return false;
	} else {
		uint16 palette[16];

		if (!UpcomVisual::select(&visual[0], visual.size(), carried, &chunk[0], chunk.size(), transfer) ||
				!UpcomVisual::prepareCarried(&chunk[0], chunk.size(), transfer, palette))
			return false;
	}

	Common::Array<byte> screen(_renderer.screen, sizeof(_renderer.screen));
	Common::RandomSource random = _state.planetRandom;

	if (!UpcomVisual::runCommands(
				&chunk[0], chunk.size(), &screen[0], screen.size(),
				[](void *source) -> uint32 {
					return static_cast<Common::RandomSource *>(source)->getRandomNumber(0xffffff);
				},
				&random))
		return false;

	if (!file.empty())
		_visualFile.swap(file);

	return true;
}

bool UpcomController::loadVisualFile() {
	if (_visualFile.empty()) {
		Common::Array<byte> file;
		if (!_resources.loadFile("BLOOD_P", file, _host) || file.empty())
			return false;

		_visualFile.swap(file);
	}

	return true;
}

bool UpcomController::canSaveUpcom() const {
	return _stage == kConversing && !_handlingInput &&
			(_submitStage == kUpcomSubmitIdle || _submitStage == kUpcomSubmitDone);
}

void UpcomController::syncIcons(Common::Serializer &s) {
	s.syncBytes(_iconData, sizeof(_iconData));
	s.syncAsByte(_iconsReady);
}

void UpcomController::resetForLoad() {
	_handlingInput = _mouthPending = _replyShowsOorxx = false;
	_submitStage = kUpcomSubmitIdle;
	_scrollDirection = 0;
}

void UpcomController::syncUpcom(Common::Serializer &s) {
	_session.synchronize(s);

	s.syncBytes(_iconData, sizeof(_iconData));
	s.syncAsUint16BE(_dictionary.base);
	s.syncAsUint16BE(_dictionary.phase);

	s.syncAsSint32BE(_markerOffset);
	s.syncAsUint16BE(_markerShift);
	s.syncAsSint32BE(_cursorOffset);
	s.syncBytes(_cursorSaved, sizeof(_cursorSaved));
	s.syncAsUint16BE(_queuedCursor);

	s.syncAsByte(_mouthPhase);
	s.syncAsByte(_preview.lastWord);
	s.syncBytes(_preview.text, sizeof(_preview.text));
	s.syncAsByte(_teleportEnabled);
	s.syncAsByte(_controls[UpcomPanel::kTeleportFlags]);
	s.syncAsByte(_replyShowsOorxx);

	_window.syncBackup(s);
	s.syncBytes(_animationData, sizeof(_animationData));

	for (uint16 &color : _primaryPalette)
		s.syncAsUint16BE(color);

	for (uint16 &color : _renderer.palettes[Planar::kCockpit])
		s.syncAsUint16BE(color);

	s.syncBytes(_alternatePalette, sizeof(_alternatePalette));
	s.syncAsByte(_renderer.splitPalette);
}

void UpcomController::resumeUpcom() {
	_state.upcomRace = Alien::race(_state.alienOffset);
	_iconsReady = true;
	_stage = kConversing;
	_panel.hand.maxY = kUpcomLimit;
	_renderer.setPalette(_renderer.splitPalette ? _primaryPalette : _renderer.palettes[Planar::kCockpit]);

	if (_renderer.splitPalette)
		_renderer.setAlternatePalette(_alternatePalette, UpcomVisual::kFirstRow, UpcomVisual::kEndRow);
}

} // namespace CBlood

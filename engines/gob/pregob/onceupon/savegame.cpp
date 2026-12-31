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
 *
 * This file is dual-licensed.
 * In addition to the GPLv3 license mentioned above, this code is also
 * licensed under LGPL 2.1. See LICENSES/COPYING.LGPL file for the
 * full text of the license.
 *
 */

#include "common/translation.h"

#include "gob/draw.h"
#include "gob/global.h"
#include "gob/gob.h"
#include "gob/surface.h"
#include "gob/util.h"

#include "gob/pregob/onceupon/onceupon.h"

namespace Gob {

namespace OnceUpon {

void OnceUpon::captureChapterCheckpoint() {
	if (_progress.section <= 0 || _progress.difficulty >= Progress::kDifficultyCount) {
		_checkpoint = Checkpoint();
		_checkpoint.valid = _progress.section == 0;
		return;
	}
	const int16 opening = (_progress.section - 1) | 1;
	// Advancing from a chapter card to its gameplay keeps the original entry.
	if (_checkpoint.valid && _checkpoint.progress.section == opening)
		return;
	_checkpoint = Checkpoint();
	_checkpoint.progress = _progress;
	_checkpoint.progress.section = opening;
	_checkpoint.progress.maximumSection = MAX(_progress.maximumSection, _progress.section);
	_checkpoint.randomSeed = _vm->_rnd.getSeed();
	_checkpoint.valid = true;
}

void OnceUpon::captureRoomCheckpoint(uint room, uint energy) {
	_checkpoint = Checkpoint();
	_checkpoint.progress = _progress;
	_checkpoint.progress.maximumSection = MAX(_progress.maximumSection, _progress.section);
	_checkpoint.randomSeed = _vm->_rnd.getSeed();
	_checkpoint.room = room;
	_checkpoint.energy = energy;
	_checkpoint.valid = true;
}

bool OnceUpon::atSaveBoundary() const {
	if (_yield == kMovieYield)
		return _scene && _scene->atSaveBoundary();
	return _yield == kInputYield;
}

bool OnceUpon::canSaveGameState(Common::U32String *msg) const {
	const bool ready = _initialized && _checkpoint.isValid() &&
		!_pendingRestore && (!_menuInputActive || _checkpoint.intro()) &&
		!_quit && atSaveBoundary();
	if (!ready && msg)
		*msg = _("Saving is temporarily unavailable.");
	return ready;
}

bool OnceUpon::canLoadGameState(Common::U32String *msg) const {
	const bool ready = _initialized && !_pendingRestore && !_quit;
	if (!ready && msg)
		*msg = _("Loading is temporarily unavailable.");
	return ready;
}

Common::Error OnceUpon::saveGameStream(Common::WriteStream &stream, bool) const {
	if (!canSaveGameState())
		return Common::kWritingFailed;
	return _checkpoint.write(stream, _vm->getGameType() == kGameTypeAbracadabra ? 0 : 1,
		_vm->getPlatform(), _vm->_global->_language, _progress.maximumSection);
}

Common::Error OnceUpon::loadGameStream(Common::SeekableReadStream &stream) {
	if (!canLoadGameState())
		return Common::kReadingFailed;
	Checkpoint checkpoint;
	const Common::ErrorCode result = checkpoint.read(stream, _vm->getGameType() == kGameTypeAbracadabra ? 0 : 1,
		_vm->getPlatform(), _vm->_global->_language);
	if (result != Common::kNoError)
		return result;
	_pendingRestore.reset(new Checkpoint(checkpoint));
	if (_scene)
		_scene->suspendMovie();
	return Common::kNoError;
}

void OnceUpon::commitRestore() {
	if (!_pendingRestore)
		return;
	const Checkpoint checkpoint = *_pendingRestore;
	_pendingRestore.reset();
	// Called by the story loop after the old scene's callbacks have returned.
#ifdef USE_TTS
	cancelNarration();
#endif
	stopSound();
	finishScene();
	// Restart saves reopen a canonical entry, independent of earlier visits.
	_dwellingHotspots = DwellingHotspots();
	const bool intro = checkpoint.intro();
	if (intro)
		resetProgress();
	else
		_progress = checkpoint.progress;
	_checkpoint = checkpoint;
	pauseGameplay();
	_clock.restart();
	setFrameRate(15);
	_introStage = intro ? kIntroLoading : kIntroDone;
	_yield = kNotYielded;
	_menuInputActive = false;
	_menuEscapePending = 0;
	_vm->_rnd.setSeed(intro ? Common::RandomSource::generateNewSeed() : checkpoint.randomSeed);
	_vm->_util->forceMouseUp();
	// All presentation is constructed from a canonical blank entry. In
	// particular, palette entries beyond the native sixteen have no history.
	Palette::State palette;
	palette.holdingBlack = true;
	_palette.adopt(palette);
	_vm->_draw->_frontSurface->clear();
	_vm->_draw->_backSurface->clear();
	_vm->_draw->_invalidatedCount = 0;
	_vm->_draw->_noInvalidated = false;
	hideCursor();
	if (checkpoint.forest()) {
		const uint variant = _progress.section == 4 ? 0 : _progress.section == 8 ? 1 : 2;
		beginForest(variant, checkpoint.room, checkpoint.energy);
	} else if (!intro) {
		beginStorySection();
	}
	pollFreshInput();
	_clock.resume();
}

} // End of namespace OnceUpon

} // End of namespace Gob

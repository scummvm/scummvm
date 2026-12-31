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
 *
 * This file is dual-licensed.
 * In addition to the GPLv3 license mentioned above, this code is also
 * licensed under LGPL 2.1. See LICENSES/COPYING.LGPL file for the
 * full text of the license.
 *
 */

#include "common/util.h"

#include "gob/gob.h"
#include "gob/util.h"

#include "gob/pregob/onceupon/onceupon.h"

namespace Gob {

namespace OnceUpon {

void OnceUpon::beginScene(SceneKind kind) {
	if (_sceneKind != kSceneNone)
		finishScene();
	_sceneKind = kind;
	_keyboard.takePresses();
	_keyboard.setContext(kind == kSceneForest ? kForestInput : kPointerInput);
	_sceneFrameRate = _vm->_util->getFrameRate();
}

void OnceUpon::finishScene() {
	if (_sceneKind == kSceneNone)
		return;
	_page.reset();
	removeSelectionCursor();
#ifdef USE_TTS
	cancelNarration();
#endif
	_acceptActivations = false;
	_activations.clear();
	const SceneKind kind = _sceneKind;
	const int16 oldRate = _sceneFrameRate;
	_scene.reset();
	_sceneKind = kSceneNone;
	if (kind == kSceneForest || kind == kSceneCastle || kind == kSceneBoss ||
		kind == kSceneHouse || kind == kSceneCharacter || kind == kSceneEnding)
		setFrameRate(oldRate);
}

void OnceUpon::runStory() {
	// Adopt loads after the current step returns, before scene exit,
	// story progression or further publication from the old scene.
	while (!_vm->shouldQuit() && !_quit) {
		if (_pendingRestore)
			commitRestore();
		if (_sceneKind == kSceneNone) {
			if (_introStage != kIntroDone) {
				switch (_introStage) {
				case kIntroLoading:
					captureChapterCheckpoint();
					showWait(10);
					break;
				case kIntroQuote:
					beginStoryText(-1);
					break;
				case kIntroTitle:
					beginTitle();
					break;
				case kIntroGameTitle:
					beginStoryText(0);
					break;
				case kIntroReady:
					showWait(17);
					break;
				case kIntroDone:
					break;
				}
				if (_sceneKind == kSceneNone)
					_introStage = (IntroStage)(_introStage + 1);
				continue;
			}
			if (_progress.difficulty == Progress::kDifficultyCount) {
				doStartMenu();
				continue;
			}
			_progress.maximumSection = MAX(_progress.maximumSection, _progress.section);
			beginStorySection();
			continue;
		}
		const SectionOutcome outcome = stepScene();
		if (outcome != kSectionContinue && outcome != kSectionRestore)
			completeScene(outcome);
	}
	if (!_vm->shouldQuit())
		showByeBye();
}

void OnceUpon::beginStorySection() {
	struct StoryEntry {
		SceneKind kind;
		int16 argument;
	};
	static const StoryEntry sections[Progress::kSectionCount] = {
		{kSceneHouse, 0}, {kSceneStory, 1}, {kSceneParents, 0},
		{kSceneStory, 2}, {kSceneForest, 0}, {kSceneStory, 3},
		{kSceneCastle, 0}, {kSceneStory, 4}, {kSceneForest, 1},
		{kSceneStory, 5}, {kSceneBoss, 0}, {kSceneStory, 6},
		{kSceneForest, 2}, {kSceneStory, 7}, {kSceneEnding, 0}
	};
	if (_progress.section < 0 || _progress.section >= Progress::kSectionCount) {
		_quit = true;
		return;
	}
	const StoryEntry &section = sections[_progress.section];
	captureChapterCheckpoint();
	switch (section.kind) {
	case kSceneHouse:
		beginHouseChoice();
		break;
	case kSceneStory:
		beginStoryText(section.argument);
		break;
	case kSceneParents:
		beginParents();
		break;
	case kSceneForest:
		beginForest(section.argument);
		break;
	case kSceneCastle:
		beginEncounter(false);
		break;
	case kSceneBoss:
		beginEncounter(true);
		break;
	case kSceneEnding:
		completeScene(playEnding());
		break;
	default:
		break;
	}
}

SectionOutcome OnceUpon::stepScene() {
	if (_pendingRestore)
		return kSectionRestore;
	if (!_scene || _vm->shouldQuit() || _quit)
		return kSectionQuit;
	SectionOutcome outcome = _scene->step();
	if (outcome == kSectionSkipRoom && !_pendingRestore)
		outcome = skipForestRoom();
	return _pendingRestore ? kSectionRestore : outcome;
}

void OnceUpon::leaveScene(SectionOutcome outcome) {
	if (outcome == kSectionRestore || _pendingRestore)
		return;
	const SceneKind kind = _sceneKind;
	// Title music continues through its normal exit fade.
	if (kind == kSceneTitle)
		fadeOut();
	if (_scene)
		_scene->leave();
	finishScene();
	if (kind == kSceneStory || kind == kSceneHouse ||
		kind == kSceneCharacter || kind == kSceneEnding)
		fadeOut();
	if (kind == kSceneHouse || kind == kSceneCharacter)
		hideCursor();
}

void OnceUpon::completeScene(SectionOutcome outcome) {
	const SceneKind kind = _sceneKind;
	leaveScene(outcome);
	if (outcome == kSectionRestore || _pendingRestore)
		return;
	if (outcome == kSectionQuit) {
		_quit = true;
		return;
	}
	if (_introStage != kIntroDone) {
		if (outcome == kSectionComplete)
			_introStage = (IntroStage)(_introStage + 1);
		return;
	}
	if ((kind == kSceneHouse && outcome == kSectionComplete) ||
		(kind == kSceneCharacter && outcome == kSectionRetry)) {
		beginCharacterCreation();
		return;
	}
	if (outcome == kSectionRetry && (kind == kSceneCastle || kind == kSceneBoss))
		_progress.section = encounterSpec(kind == kSceneBoss).retrySection;
	else if (outcome == kSectionComplete && kind != kSceneEnding)
		_progress.section = MIN(_progress.section + 1, Progress::kSectionCount - 1);
}

} // End of namespace OnceUpon

} // End of namespace Gob

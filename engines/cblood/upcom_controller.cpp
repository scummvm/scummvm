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

#include "cblood/debug.h"
#include "cblood/input.h"
#include "cblood/native_save.h"
#include "cblood/planar.h"
#include "cblood/screen_controller.h"
#include "cblood/upcom_gate.h"
#include "common/debug.h"
#include "graphics/fonts/ataristfont.h"

namespace CBlood {

void UpcomController::initUpcomData() {
	_resources.readResource(Atari::kUpcomActions, _controls, sizeof(_controls));
	_dictionary.phase = _resources.readU16(Atari::kScrollPhase);
	_dictionary.base = _resources.readU16(Atari::kDictionaryBase);
	_markerShift = _resources.readU16(Atari::kMarkerShift);
	_session.cursor = _resources.readU16(Atari::kSentenceCursor);
	_mouthPhase = _resources.readU8(Atari::kMouthPhase);
	_preview.lastWord = _resources.readU8(Atari::kLastWord);

	for (uint i = 0; i < 16; ++i)
		_primaryPalette[i] = _resources.readU16(Atari::kUpcomPalette + i * 2);

	_resources.readResource(Atari::kUpcomAlternate, _alternatePalette, sizeof(_alternatePalette));
}

void UpcomController::open(const byte *field) {
	_stage = kOpening;
	if (_options.originalTiming())
		_host.queueDraw(kUpcomEntryRestore);

	byte flightPalette[32];

	for (int i = 0; i < 16; ++i)
		WRITE_BE_UINT16(flightPalette + i * 2, _renderer.currentPalette[i]);

	_renderer.setAlternatePalette(flightPalette, UpcomVisual::kFirstRow, UpcomVisual::kEndRow);
	_renderer.splitPalette = true;

	if (_options.originalTiming())
		_window.drawWindowStrips(Resources::kUpcomStrips);

	if (_host.shouldQuit())
		return;

	if (!prepareAlien(field)) {
		if (!_host.shouldQuit())
			leaveContact();
		return;
	}

	if (_animation.negative) {
		leaveContact();
		return;
	}

	applyUpcomPalettes();
	_sound.startSpeech(Sound::kUpcomActivated);

	if (!prepareVocabulary()) {
		if (!_host.shouldQuit())
			leaveContact();
		return;
	}

	startUpcomPanel();
}

bool UpcomController::prepareAlien(const byte *field) {
	if (!_resources.loadFile("BLOOD_P", _visualFile, _host) || _visualFile.empty()) {
		_visualFile.clear();
		warning("cblood: cannot load BLOOD_P for UPCOM");
		return false;
	}

	memcpy(_animationData, field, sizeof(_animationData));

	if (!UpcomVisual::select(&_visualFile[0], _visualFile.size(), (int16)_state.alienOffset,
				_animationData, sizeof(_animationData), _animation)) {
		warning("cblood: invalid BLOOD_P visual resource");
		_visualFile.clear();
		return false;
	}

	debugC(1, kDebugUpcom, "cblood: UPCOM visual prepared race=%u bytes=%u negative=%d",
			_state.upcomRace, _animation.copied, _animation.negative);
	return true;
}

bool UpcomController::prepareVocabulary() {
	if (!_iconsReady) {
		Common::Array<byte> iconFile;
		const byte *status = NativeSave::Runtime(_state.nativeSaveState).wordStatus();

		if (!_resources.loadFile("IKON.DTA", iconFile, _host) || iconFile.empty() ||
				!UpcomVocabulary::unpack(&iconFile[0], iconFile.size(), status, _iconData,
						sizeof(_iconData))) {
			warning("cblood: cannot prepare IKON.DTA for UPCOM");
			return false;
		}

		_iconsReady = true;
	}

	UpcomVocabulary::Script script = {};
	if (!UpcomVocabulary::lookup(&_state.dialogue[0], _state.dialogue.size(), _state.upcomRace, script)) {
		warning("cblood: invalid UPCOM script resource");
		return false;
	}

	_session.selectScript(script.start, script.companion);

	if (!UpcomVocabulary::reveal(&_state.dialogue[0], _state.dialogue.size(), _iconData,
				sizeof(_iconData), script)) {
		warning("cblood: invalid UPCOM script resource");
		return false;
	}

	debugC(1, kDebugUpcom, "cblood: UPCOM script prepared race=%u offset=%x companion=%x",
			_state.upcomRace, script.start, script.companion);
	return true;
}

void UpcomController::update() {
	switch (_stage) {
	case kUpcomEntrySpeech:
	case kUpcomEntryReply:
		updateUpcomEntry();
		break;
	case kConversing:
		updateConversation(_panel.frameWait);
		break;
	default:
		break;
	}
}

void UpcomController::toggleScriptOption() {
	Dialogue::Flags flags = _state.scriptFlags();
	if (!flags.contains(Dialogue::kOptionalBranch))
		error("CBlood: missing UPCOM option state");

	flags.toggle(Dialogue::kOptionalBranch);
	UpcomPanel::flipOptionIndicator(_renderer.screen);
}

void UpcomController::handleMouth() {
	if (!_panel.hand.consumeClick(kHandLeft))
		return;

	if (_session.ending())
		leaveContact();
	else if (_session.awaitingResume())
		submitUpcom(UpcomScript::kResumeReply);
	else if (_session.hasInput())
		submitUpcom(UpcomScript::kStartSentence);
}

void UpcomController::queueSentenceCursor() {
	const uint16 cursor = _session.cursorSlot();
	_host.waitForDraw();

	if (!_host.shouldQuit()) {
		_queuedCursor = cursor;
		_host.queueDraw(kUpcomSentenceCursor);
	}
}

void UpcomController::selectWord(uint action, uint16 x, uint16 y) {
	UpcomSession &session = _session;
	const bool clicked = (_panel.hand.pressed & kHandLeft) != 0;
	if (clicked && action == UpcomPanel::kEnteredWord) {
		_panel.hand.consumeClick(kHandLeft);
		session.cursor = UpcomPanel::relativeX(_controls, action, x) / UpcomPanel::kColumnUnits;
		queueSentenceCursor();
		return;
	}

	const int symbol = _dictionary.symbolAt(action, x, y, {_controls, sizeof(_controls)},
			{session.text, sizeof(session.text)});
	if (symbol < 0)
		error("CBlood: invalid UPCOM dictionary selection");

	if (!clicked || action == UpcomPanel::kReplyWord) {
		const auto &font = Graphics::AtariSTFont::kFontData;

		if (_state.dialogue.empty() || _preview.show(symbol, {_renderer.screen, sizeof(_renderer.screen)},
				{_iconData, sizeof(_iconData)}, {_state.dialogue.data(), (uint)_state.dialogue.size()},
				{font, sizeof(font)}) == WordPreview::kInvalid)
			error("CBlood: invalid UPCOM preview");
		return;
	}

	_panel.hand.consumeClick(kHandLeft);
	uint16 header;
	if (!UpcomVocabulary::readHeader(_iconData, sizeof(_iconData), symbol, header))
		error("CBlood: invalid UPCOM dictionary symbol");

	UpcomSentence sentence{session.text, sizeof(session.text), session.cursor};
	if (sentence.insert(session.panelMode(), header, symbol)) {
		debugC(1, kDebugUpcom, "cblood: UPCOM word inserted symbol=%d", symbol);
		_host.queueDraw(kUpcomSentenceRow);
		queueSentenceCursor();
	}

	_panel.hand.pressed = 0;
	debugC(1, kDebugUpcom, "cblood: UPCOM insertion finished");
}

void UpcomController::dispatchUpcomInput() {
	uint16 x = 0, y = 0;
	_scrollDirection = 0;
	const int action = UpcomPanel::hitTest(
			_controls, sizeof(_controls), _panel.hand.x, _panel.hand.y, _panel.hand.pressed, x, y);

	switch (action) {
	case UpcomPanel::kInvalidTable:
		error("CBlood: invalid UPCOM action table");
	case UpcomPanel::kMouth:
		handleMouth();
		break;
	case UpcomPanel::kExit:
		if (_panel.hand.consumeClick(kHandLeft))
			leaveContact();
		break;
	case UpcomPanel::kTeleportAboard:
		teleportUpcomAlien();
		break;
	case UpcomPanel::kScriptOption:
		if (_panel.hand.consumeClick(kHandLeft))
			_host.queueDraw(kUpcomOption);
		break;
	case UpcomPanel::kScrollBack:
	case UpcomPanel::kScrollForward:
		if (_options.originalScroll()) {
			scrollUpcomDictionary(action == UpcomPanel::kScrollForward);
		} else {
			_scrollDirection = action == UpcomPanel::kScrollForward ? 1 : -1;
			_panel.hand.pressed = 0;
		}
		break;
	case UpcomPanel::kScrollBar:
		dragDictionary(x);
		break;
	case UpcomPanel::kDeleteWord:
		deleteWord();
		break;
	case UpcomPanel::kDictionary:
	case UpcomPanel::kReplyWord:
	case UpcomPanel::kEnteredWord:
		selectWord(action, x, y);
		break;
	default:
		break;
	}
}

void UpcomController::dragDictionary(uint16 x) {
	if (_panel.hand.held) {
		_dictionary.base = UpcomPanel::scrollBarBase(_controls, x);
		_dictionary.phase = 0;
		_host.queueDraw(kUpcomMarker);

		if (!UpcomPanel::redrawDictionary(_renderer.screen, sizeof(_renderer.screen), _iconData,
					sizeof(_iconData), _dictionary.base, _dictionary.phase,
					_panel.hand.pressed))
			error("CBlood: invalid UPCOM dictionary redraw");
	}
	_panel.hand.pressed = 0;
}

void UpcomController::deleteWord() {
	if (_panel.hand.pressed & kHandLeft) {
		UpcomSentence sentence{_session.text, sizeof(_session.text), _session.cursor};
		if (!sentence.erase(_panel.hand.pressed))
			error("CBlood: invalid UPCOM sentence cursor");

		drawUpcomSentence(false);
		queueSentenceCursor();
	}
	_panel.hand.pressed = 0;
}

void UpcomController::tickUpcomScroll() {
	const int direction = _scrollDirection;
	_scrollDirection = 0;

	if (direction && _stage == kConversing && !_handlingInput)
		scrollUpcomDictionary(direction > 0);
}

void UpcomController::scrollUpcomDictionary(bool forward) {
	_panel.hand.pressed = 0;
	const UpcomDictionary previous = _dictionary;
	if (!_dictionary.scroll(forward))
		return;

	// The incoming right edge belongs to the old viewport's next column.
	const UpcomDictionary source = forward && !_options.originalScroll() ? previous : _dictionary;

	if (_options.originalScroll())
		_host.waitForDraw();

	if (_host.shouldQuit())
		return;

	_scrollPhase = source.phase;
	_scrollOffset = UpcomVocabulary::iconOffset(source.base);
	_scrollForward = forward;

	if (_options.originalScroll())
		_host.queueDraw(kUpcomScroll);
	else
		drawUpcomScroll();
}

void UpcomController::startUpcomPanel() {
	if (_options.originalTiming())
		_host.queueDraw(kUpcomInitialMouth);

	_panel.hand.maxY = kUpcomLimit;
	_markerOffset = -1;

	if (_options.originalTiming())
		_host.queueDraw(kUpcomDictionary);

	memset(_session.text, 0, UpcomScript::kRowSlots);
	_cursorOffset = -1;

	if (_options.originalTiming()) {
		_host.queueDraw(kUpcomInitialReplyRow);
		_host.queueDraw(kUpcomSentenceRow);
	}

	_queuedCursor = _session.cursorSlot();

	if (_options.originalTiming()) {
		_host.queueDraw(kUpcomSentenceCursor);
	} else {
		_host.queueDraw(kUpcomEntryRestore);
		_host.waitForDraw();

		if (_host.shouldQuit())
			return;
	}

	if (!UpcomVisual::initializeCommands(_animationData, sizeof(_animationData), _animation) ||
			!runAlienFrame())
		error("CBlood: invalid UPCOM initial visual stream");
	_stage = kUpcomEntrySpeech;
}

void UpcomController::updateUpcomEntry() {
	if (_stage == kUpcomEntrySpeech) {
		if (_sound.isPlaying())
			return;

		_panel.hand.x = Planar::kWidth / 2;
		_panel.hand.y = 78;
		_state.alienRewrite = 0xffff;
		_session.clearText();
		_stage = kUpcomEntryReply;
		submitUpcom(UpcomScript::kStartSentence);
	}

	if (!advanceUpcomSubmission())
		return;

	_panel.upcomReplyCounter = 8;
	UpcomPanel::enableTeleport(_controls, false);
	UpcomPanel::clearOption(_renderer.screen);
	_stage = kConversing;
	debugC(1, kDebugUpcom, "cblood: UPCOM panel ready race=%u", _state.upcomRace);
}

void UpcomController::updateConversation(uint16 &frameWait) {
	if (_handlingInput)
		return;

	if (_submitStage != kUpcomSubmitIdle && _submitStage != kUpcomSubmitDone) {
		if (!advanceUpcomSubmission())
			return;

		debugC(1, kDebugUpcom, "cblood: UPCOM reply completed mode=%d", _session.panelMode());
		_submitStage = kUpcomSubmitIdle;
	}

	const bool composing = _session.composing();
	const bool ending = _session.ending();

	if (!_mouthPending && (int16)_panel.upcomReplyCounter < 0) {
		_panel.upcomReplyCounter = 16;
		_panel.clock.poll();

		const bool oldPhase = (_mouthPhase & 1) != 0;
		_mouthPhase ^= 1;
		_pendingMouthFrame = !oldPhase && !composing;
		_mouthPending = true;
	}

	if (_mouthPending) {
		if (_host.hasPendingDraw())
			return;

		queueUpcomMouth(_pendingMouthFrame);
		_mouthPending = false;
	}

	if (!ending && (int16)frameWait < 0) {
		frameWait = (_state.planetRandom.getRandomNumber(0xffffff) & 15) + 5;
		if (!runAlienFrame())
			error("CBlood: invalid UPCOM idle visual stream");
	}

	_handlingInput = true;
	dispatchUpcomInput();
	_handlingInput = false;
}

void UpcomController::submitUpcom(UpcomScript::Operation operation) {
	const UpcomScript::Environment env = {
		_state.dialogue.data(), _state.dialogue.size(), _panel.clock.elapsed(), _panel.clock.displayed(),
		[](void *source) -> uint32 {
			return static_cast<Common::RandomSource *>(source)->getRandomNumber(0xffffff);
		},
		&_state.planetRandom, UpcomPanel::applyEffect, _renderer.screen
	};
	const UpcomScript::Dictionary dictionary = {
		_iconData + UpcomVocabulary::kMappingSize, _iconData,
		_state.alienPlanets, sizeof(_state.alienPlanets)
	};

	UpcomScript::ScanOutcome outcome;
	if (!_session.process(operation, env, dictionary, outcome))
		error("CBlood: invalid UPCOM script state");

	if (outcome == UpcomScript::kScanCleanup) {
		_submitStage = kClearSentence;
	} else {
		startUpcomReply();
		_submitStage = kPresentReply;
	}
}

bool UpcomController::advanceUpcomSubmission() {
	for (;;) {
		switch (_submitStage) {
		case kClearSentence:
			if (_host.hasPendingDraw())
				return false;

			_host.queueDraw(kUpcomSentenceRow);
			_queuedCursor = _session.cursorSlot();
			_submitStage = kResetCursor;
			break;
		case kResetCursor:
			if (_host.hasPendingDraw())
				return false;

			_host.queueDraw(kUpcomSentenceCursor);
			startUpcomReply();
			_submitStage = kPresentReply;
			break;
		case kPresentReply:
			if (!advanceUpcomReply())
				return false;

			_submitStage = kCheckTeleport;
			break;
		case kCheckTeleport:
			_submitStage = kUpdatingButtons;

			if ((int16)_state.carriedAlienOffset < 0) {
				const Dialogue::Flags flags = _state.scriptFlags();
				if (!flags.hasBytes(Dialogue::kPackedBytes))
					error("CBlood: missing UPCOM target state");

				_teleportEnabled = flags.test(Dialogue::kAllowTeleport) && (int16)flags.target() >= 0;
				UpcomPanel::enableTeleport(_controls, _teleportEnabled);
				_panel.updateButtons(_teleportEnabled ? kTeleportButton : kNoButtons);
			}

			_submitStage =
					_session.ending() ? kRestoreReply : kUpcomSubmitDone;
			break;
		case kUpdatingButtons:
			return false;
		case kRestoreReply:
			if (_host.hasPendingDraw())
				return false;

			_host.queueDraw(kUpcomReplyRestore);
			_renderer.splitPalette = false;
			_renderer.setPalette(_renderer.palettes[Planar::kCockpit]);
			_submitStage = kUpcomSubmitDone;

			return true;
		case kUpcomSubmitIdle:
		case kUpcomSubmitDone:
			return true;
		}
	}
}

void UpcomController::startUpcomReply() {
	_presenter = UpcomPresenter::State();
}

bool UpcomController::advanceUpcomReply() {
	for (;;) {
		uint16 buttons = ((uint16)_panel.hand.held << 8) | _panel.hand.pressed;
		uint32 visualPc = READ_BE_UINT32(_animationData + UpcomVisual::kCommands);

		UpcomPresenter::Context context = {
			buttons, _panel.hand.flags, _panel.upcomReplyCounter,
			_host.hasPendingDraw(), _sound.isPlaying(), visualPc,
			READ_BE_UINT32(_animationData + UpcomVisual::kIdle),
			READ_BE_UINT32(_animationData + UpcomVisual::kReply),
			_animationData[UpcomVisual::kVoiceRate], _session.reply()
		};

		const UpcomPresenter::Action action = UpcomPresenter::advance(_presenter, context);

		_panel.hand.held = buttons >> 8;
		_panel.hand.pressed = (byte)buttons;
		WRITE_BE_UINT32(_animationData + UpcomVisual::kCommands, visualPc);

		switch (action) {
		case UpcomPresenter::kWait:
			return false;
		case UpcomPresenter::kDrawReply:
			_host.queueDraw(kUpcomReplyRow);
			break;
		case UpcomPresenter::kRunVisual:
			if (!runAlienFrame())
				error("CBlood: invalid UPCOM visual stream");

			break;
		case UpcomPresenter::kSpeak:
			if (!_sound.startAlienWord(_presenter.token, _presenter.timerData))
				error("CBlood: invalid UPCOM speech window");

			break;
		case UpcomPresenter::kRevealGlyph:
			queueUpcomGlyph(_presenter.token, _presenter.slot);
			UpcomPresenter::glyphPublished(_presenter);
			break;
		case UpcomPresenter::kDone:
			return true;
		}
	}
}

} // namespace CBlood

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

#include "cblood/input.h"
#include "cblood/native_save.h"
#include "cblood/planar.h"
#include "cblood/screen_controller.h"
#include "cblood/upcom_gate.h"
#include "common/debug.h"

namespace CBlood {

bool UpcomController::draw(DrawJob job) {
	switch (job) {
	case kUpcomEntryRestore:
		restoreUpcomEntry();
		break;
	case kUpcomGlyphStart:
	case kUpcomGlyphEnd:
		drawUpcomGlyph(job == kUpcomGlyphStart);
		break;
	case kUpcomReplyRow:
	case kUpcomInitialReplyRow:
		drawUpcomReplyRow(job == kUpcomInitialReplyRow);
		break;
	case kUpcomSentenceRow:
	case kUpcomSentenceCursor:
		drawUpcomSentence(job == kUpcomSentenceCursor);
		break;
	case kUpcomReplyRestore:
		restoreUpcomReply();
		break;
	case kUpcomScroll:
		drawUpcomScroll();
		break;
	case kUpcomMarker:
		drawUpcomMarker();
		break;
	case kUpcomChamberClear:
	case kUpcomChamberBand:
		drawUpcomChamber(job == kUpcomChamberBand);
		break;
	case kUpcomMouth:
	case kUpcomInitialMouth:
		drawUpcomMouth(job == kUpcomInitialMouth);
		break;
	case kUpcomDictionary:
		drawUpcomDictionary();
		break;
	default:
		return false;
	}

	return true;
}

bool UpcomController::runAlienFrame() {
	return UpcomVisual::runCommands(
			_animationData, sizeof(_animationData), _renderer.screen, sizeof(_renderer.screen),
			[](void *source) -> uint32 {
				return static_cast<Common::RandomSource *>(source)->getRandomNumber(0xffffff);
			},
			&_state.planetRandom);
}

void UpcomController::sweepUpcomChamber() {
	if (!UpcomPanel::saveChamber(
				_renderer.screen, sizeof(_renderer.screen), _animationData, sizeof(_animationData)))
		error("CBlood: invalid UPCOM chamber save");

	UpcomPanel::beginChamberSweep(_chamberBand);

	for (int i = 0; i < UpcomPanel::kChamberSteps && !_host.shouldQuit(); ++i) {
		if (_options.originalTiming())
			_host.queueDraw(kUpcomChamberClear);

		_host.queueDraw(kUpcomChamberBand);
		UpcomPanel::advanceChamberSweep(_chamberBand);
	}
}

void UpcomController::drawUpcomChamber(bool band) {
	if (!band || !_options.originalTiming()) {
		if (!UpcomPanel::clearChamber(_renderer.screen, sizeof(_renderer.screen),
				_renderer.cockpit + UpcomPanel::kChamberStart,
					sizeof(_renderer.cockpit) - UpcomPanel::kChamberStart, Planar::kPitch))
			error("CBlood: invalid UPCOM chamber background");
	}

	if (band && !UpcomPanel::drawChamberBand(_renderer.screen, sizeof(_renderer.screen), _animationData,
			sizeof(_animationData), _chamberBand))
		error("CBlood: invalid UPCOM chamber band");
}

void UpcomController::drawUpcomMarker() {
	if (!UpcomPanel::updateDictionaryMarker(_renderer.screen, sizeof(_renderer.screen), _markerInitial,
				sizeof(_markerInitial), _dictionary.base, _markerOffset, _markerShift))
		error("CBlood: invalid UPCOM dictionary marker");
}

void UpcomController::drawUpcomScroll() {
	if (_scrollOffset > sizeof(_iconData) ||
			!UpcomPanel::scrollDictionary(_renderer.screen, sizeof(_renderer.screen), _markerInitial,
					sizeof(_markerInitial), _iconData + _scrollOffset,
					sizeof(_iconData) - _scrollOffset, _dictionary.base, _scrollPhase,
					_scrollForward, _markerOffset, _markerShift))
		error("CBlood: invalid UPCOM scroll state");
}

void UpcomController::applyUpcomPalettes() {
	_primaryPalette[1] = _animation.primaryColor;
	memcpy(_alternatePalette, _animation.palette, sizeof(_animation.palette));
	_renderer.setPalette(_primaryPalette);
	_renderer.setAlternatePalette(_alternatePalette, UpcomVisual::kFirstRow, UpcomVisual::kEndRow);
	_renderer.splitPalette = true;
}

void UpcomController::drawUpcomDictionary() {
	if (_options.originalTiming())
		_host.queueDraw(kUpcomMarker);

	if (!UpcomPanel::redrawDictionary(_renderer.screen, sizeof(_renderer.screen), _iconData,
				sizeof(_iconData), _dictionary.base, _dictionary.phase, _panel.hand.pressed))
		error("CBlood: invalid UPCOM dictionary redraw");
}

void UpcomController::queueUpcomMouth(bool frameA) {
	_host.waitForDraw();

	if (_host.shouldQuit())
		return;

	_mouthFrameA = frameA;
	_host.queueDraw(kUpcomMouth);
}

void UpcomController::drawUpcomMouth(bool initial) {
	const uint source = (initial || _mouthFrameA) ? Atari::kMouthFrameA : Atari::kMouthFrameB;
	const uint rows = initial ? 29 : 26;
	byte saved[29 * 24];

	if (_resources.bloodM.size() < source + rows * 16 ||
			!UpcomPanel::drawMouth(_renderer.screen, sizeof(_renderer.screen), saved, sizeof(saved),
					&_resources.bloodM[source], _resources.bloodM.size() - source, rows))
		error("CBlood: invalid UPCOM mouth image");
}

void UpcomController::queueUpcomGlyph(byte symbol, byte slot) {
	if (slot >= UpcomScript::kRowSlots)
		error("CBlood: invalid UPCOM glyph slot");

	_host.waitForDraw();
	_glyphSymbol = symbol;
	_glyphSlot = slot;
	_host.queueDraw(kUpcomGlyphStart);
}

void UpcomController::drawUpcomReplyRow(bool initial) {
	if (!UpcomPanel::drawSymbols(_renderer.screen, sizeof(_renderer.screen), UpcomPanel::kReplyStart, _iconData,
				sizeof(_iconData), _session.text + (initial ? 0 : UpcomScript::kRowSlots)))
		error("CBlood: invalid UPCOM reply data");
}

void UpcomController::drawUpcomSentence(bool cursor) {
	if (cursor) {
		if (_resources.bloodM.size() < Atari::kTextCursor + 7 * 16 ||
				!UpcomPanel::drawSentenceCursor(_renderer.screen, sizeof(_renderer.screen), _cursorSaved,
						&_resources.bloodM[Atari::kTextCursor], _queuedCursor, _cursorOffset))
			error("CBlood: invalid UPCOM sentence cursor");
	} else if (!UpcomPanel::drawSymbols(_renderer.screen, sizeof(_renderer.screen),
			UpcomPanel::kSentenceStart, _iconData, sizeof(_iconData), _session.text)) {
		error("CBlood: invalid UPCOM sentence data");
	}
}

void UpcomController::restoreUpcomReply() {
	_window.restoreUpcomReply();
	_replyShowsOorxx = _panel.revealFrame >= CockpitPanel::kOorxxFullyVisible;
}

void UpcomController::drawUpcomGlyph(bool first) {
	if (first)
		_host.queueDraw(kUpcomGlyphEnd);

	if (!UpcomPanel::drawSymbol(_renderer.screen, sizeof(_renderer.screen),
			UpcomPanel::kReplyStart + _glyphSlot * Planar::kGroupBytes,
			_iconData, sizeof(_iconData), first ? 1 : _glyphSymbol))
		error("CBlood: invalid UPCOM glyph data");
}

void UpcomController::restoreUpcomEntry() {
	_window.restoreUpcomEntry();

	if (!_options.originalTiming()) {
		_window.drawWindowStrips(Resources::kUpcomStrips);
		drawUpcomMouth(true);
		drawUpcomDictionary();
		drawUpcomMarker();
		drawUpcomReplyRow(true);
		drawUpcomSentence(false);
		drawUpcomSentence(true);
		_panel.frameWait = 0xffff;
	}
}

} // namespace CBlood

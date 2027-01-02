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

#ifndef CBLOOD_UPCOM_CONTROLLER_H
#define CBLOOD_UPCOM_CONTROLLER_H

#include "cblood/planet_window.h"
#include "cblood/upcom_panel.h"
#include "cblood/upcom_presenter.h"
#include "cblood/upcom_session.h"
#include "cblood/upcom_visual.h"
#include "cblood/upcom_vocabulary.h"
#include "common/array.h"

namespace Common {
class Serializer;
}

namespace CBlood {

class UpcomController : private ScreenContext {
public:
	UpcomController(const ScreenContext &context, PlanetWindow &window, const GameOptions &options)
		: ScreenContext(context), _window(window), _options(options) {}

	void initUpcomData();
	void open(const byte *field);
	void close() { _stage = kClosed; }
	bool active() const { return _stage != kClosed; }
	void update();
	void tickUpcomScroll();
	bool draw(DrawJob job);

	void leaveContact(bool refreshAlien = true);
	void toggleScriptOption();

	bool canSaveUpcom() const;
	void syncUpcom(Common::Serializer &s);
	void syncIcons(Common::Serializer &s);
	void resetForLoad();
	void resumeUpcom();
	bool checkLoadVisual(const byte *workspace);
	bool loadVisualFile();
	bool restorePassenger();
	void restoreAssets(const byte *workspace);

private:
	enum Stage {
		kClosed,
		kOpening,
		kUpcomEntrySpeech,
		kUpcomEntryReply,
		kConversing,
		kReturning
	};

	PlanetWindow &_window;
	const GameOptions &_options;
	Stage _stage = kClosed;

	bool prepareAlien(const byte *field);
	bool prepareVocabulary();
	void restoreContact(bool refreshAlien);
	void restoreUpcomEntry();
	void drawUpcomGlyph(bool first);
	void drawUpcomReplyRow(bool initial);
	void drawUpcomSentence(bool cursor);
	void restoreUpcomReply();
	void drawUpcomScroll();
	void drawUpcomMarker();
	void drawUpcomChamber(bool band);
	void drawUpcomMouth(bool initial);
	void drawUpcomDictionary();

	Common::Array<byte> _visualFile;
	byte _animationData[0x4800] = {};
	UpcomVisual::Transfer _animation = {};
	uint16 _primaryPalette[16] = {};
	byte _alternatePalette[32] = {};

	void applyUpcomPalettes();
	bool runAlienFrame();

	void beginTorkaEnding();
	void showTorkaEnding();

	byte _iconData[0x2000] = {};
	bool _iconsReady = false;
	byte _glyphSymbol = 0, _glyphSlot = 0;

	bool _mouthFrameA = false;
	byte _mouthPhase = 0;
	WordPreview _preview;
	bool _mouthPending = false, _pendingMouthFrame = false, _handlingInput = false;

	void queueUpcomMouth(bool frameA);
	void updateConversation(uint16 &frameWait);
	void updateUpcomEntry();
	void startUpcomPanel();
	void queueUpcomGlyph(byte symbol, byte slot);

	void dispatchUpcomInput();
	void dragDictionary(uint16 x);
	void deleteWord();
	void handleMouth();
	void selectWord(uint action, uint16 x, uint16 y);
	void queueSentenceCursor();
	void scrollUpcomDictionary(bool forward);
	void startUpcomReply();
	bool advanceUpcomReply();

	void submitUpcom(UpcomScript::Operation operation);
	bool advanceUpcomSubmission();

	UpcomPresenter::State _presenter;
	UpcomSession _session;

	enum UpcomSubmitStage {
		kUpcomSubmitIdle,
		kClearSentence,
		kResetCursor,
		kPresentReply,
		kCheckTeleport,
		kUpdatingButtons,
		kRestoreReply,
		kUpcomSubmitDone
	};

	UpcomSubmitStage _submitStage = kUpcomSubmitIdle;
	bool _teleportEnabled = true;

	byte _cursorSaved[168] = {};
	int32 _cursorOffset = -1;
	uint16 _queuedCursor = 0;

	UpcomDictionary _dictionary;
	uint16 _scrollPhase = 0;
	uint32 _scrollOffset = 0;
	bool _scrollForward = false;
	int _scrollDirection = 0;

	int32 _markerOffset = -1;
	uint16 _markerShift = 0;
	byte _markerInitial[130] = {};
	byte _controls[UpcomPanel::kActionTableBytes] = {};

	UpcomPanel::ChamberBand _chamberBand;

	void sweepUpcomChamber();
	void teleportUpcomAlien();

	bool _replyShowsOorxx = false;
};

} // namespace CBlood

#endif

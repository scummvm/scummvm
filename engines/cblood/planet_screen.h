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
#ifndef CBLOOD_PLANET_SCREEN_H
#define CBLOOD_PLANET_SCREEN_H
#include "cblood/screen.h"
#include "cblood/planet.h"
#include "cblood/destruction.h"
#include "cblood/geophoto.h"
#include "cblood/flight_loop.h"
#include "cblood/flight_scenery.h"
#include "cblood/upcom_visual.h"
#include "cblood/upcom_vocabulary.h"
#include "cblood/upcom_presenter.h"
#include "cblood/upcom_session.h"
#include "cblood/upcom_panel.h"
#include "common/array.h"
namespace Common { class Serializer; }
namespace CBlood {
class PlanetScreen : public Screen {
public:
	PlanetScreen(ScreenController &host, GameState &state, Resources &resources,
		Renderer &renderer, CockpitPanel &panel, Sound &sound);
	void initData();
	bool atariDrawTiming() const { return _atariDrawTiming; }
	void setPlanet(uint16 coordinate);
	void enterFromMap() { _fromMap = true; }
	void enterHyperspace(bool fromMap) { _travelQueued = true; _fromMap = fromMap; }
	void enterReactivation() { _reactivationQueued = true; }
	bool writeSave(Common::WriteStream &stream);
	bool readSavedState(Common::SeekableReadStream &stream);
	bool finishLoadedGame();
	bool canSaveUpcom() const;
	bool canSaveView() const { return _planetActive || _emptyView; }
	void syncWorld(Common::Serializer &s);
	void syncView(Common::Serializer &s, bool map);
	bool checkSave(const byte *workspace, bool upcom);
	void syncUpcom(Common::Serializer &s);
	void resetForLoad();
	void resumeUpcom();
	bool open() override;
	void close() override;
	void handleInput() override;
	void handleEvent(const Common::Event &event) override;
	bool paletteFrame();
	void update(uint32 now) override;
	void render() override;
	void backupFlightBackground();
	void tickFlightFeedback();
	void tickFlightInput();
	void restoreFlightBackground();
	void restoreUpcomEntry();
	void drawUpcomGlyph(bool first);
	void drawUpcomReplyRow(bool initial);
	void drawUpcomSentence(bool cursor);
	void restoreUpcomReply();
	void drawUpcomScroll();
	void tickUpcomScroll();
	void drawUpcomMarker();
	void drawUpcomOption();
	void drawUpcomChamber(bool band);
	void drawUpcomMouth(bool initial);
	void drawUpcomDictionary();
private:
	bool _travelQueued = false;
	bool _reactivationQueued = false;
	enum FlightStage { kNoFlight, kLandingSpeech, kReactivationSpeech, kDescentWait, kDescent, kDescentPacket, kPilotFlight, kPilotFrameEnd, kCollisionSound, kCrashNoise,
		kSceneryApproach, kSceneryWipe, kSceneryComplete, kContactRejected, kContactLanding, kTeleportSpeech,
		kUpcomEntrySpeech, kUpcomEntryReply, kUpcomOwner, kFlightBoundary };
	void startFlight(bool reactivation = false);
	void finishFlight();
	void updateFlight(uint32 now);
	void showFlightFrame(bool steer);
	void sendFlightPacket();
	void beginScenery(uint32 now);
	void beginSceneryWipe(uint32 now);
	void flightEvent(const Common::Event &event);
	void beginContact();
	void teleportAlienDown();
	void leaveContact(bool refreshAlien = true);
	void restoreContact(bool refreshAlien);
	FlightModel _flight = {};
	FlightStage _flightStage = kNoFlight;
	bool _flightQueued = false;
	bool _landingVoice = false;
	bool _flightFatal = false;
	bool _flightFeedbackPending = false;
	int _flightFeedbackFrames = -1;
	bool _atariDrawTiming = false;
	bool _sceneryReady = false, _sceneryResume = false;
	int _sceneryRow = 0;
	byte _scenerySpans[40] = {}, _scenerySpan[6] = {}, _sceneryRows[0x3300] = {};
	byte _sceneryWorkspace[0x720] = {}, _sceneryThresholds[26] = {};
	Common::Array<byte> _upcomVisualFile;
	byte _upcomVisualChunk[0x4800] = {};
	UpcomVisual::Transfer _upcomVisual = {};
	uint16 _upcomPrimaryPalette[16] = {};
	byte _upcomAlternatePalette[32] = {};
	void applyUpcomPalettes();
	bool runAlienFrame();
	void beginTorkaEnding();
	void showTorkaEnding();
	bool checkLoadVisual(const byte *workspace);
	Common::Array<byte> _upcomIconFile;
	byte _upcomIconWork[0x2000] = {};
	UpcomVocabulary::Script _upcomScript = {};
	bool _upcomIconsReady = false;
	byte _upcomGlyphSymbol = 0, _upcomGlyphSlot = 0;
	bool _upcomMouthFrameA = false;
	byte _upcomMouthPhase = 0;
	byte _upcomLastText = 0, _upcomPreviewText[13] = {};
	bool _upcomOwnerWaitingMouth = false, _upcomOwnerFrameA = false, _upcomDispatching = false;
	void queueUpcomMouth(bool frameA);
	void updateUpcomOwner(uint16 &frameWait);
	void updateUpcomEntry();
	void startUpcomPanel();
	void drawWindowStrips(uint32 table);
	void queueUpcomGlyph(byte symbol, byte slot);
	enum { kUpcomHandled = -3 };
	int dispatchUpcomInput(uint16 &x, uint16 &y);
	void scrollUpcomDictionary(bool forward);
	void startUpcomReply();
	bool advanceUpcomReply();
	void submitUpcom(bool resume);
	bool advanceUpcomSubmission();
	UpcomPresenter::State _upcomPresenter;
	UpcomSession _upcomSession;
	enum UpcomSubmitStage { kUpcomSubmitIdle, kUpcomCleanupRow, kUpcomCleanupCursor, kUpcomPresent, kUpcomTail, kUpcomTailBusy, kUpcomTailRestore, kUpcomSubmitDone };
	UpcomSubmitStage _upcomSubmitStage = kUpcomSubmitIdle;
	bool _upcomTeleportEnabled = true;
	byte _upcomCursorSaved[168] = {};
	int32 _upcomCursorDestination = -1;
	uint16 _upcomQueuedCursor = 0;
	uint16 _upcomDictionaryBase = 0, _upcomDictionaryPhase = 0, _upcomScrollPhase = 0;
	uint32 _upcomScrollOffset = 0;
	bool _upcomScrollForward = false;
	int _scrollDirection = 0;
	int32 _upcomMarkerDestination = -1;
	uint16 _upcomMarkerShift = 0;
	byte _upcomMarkerInitial[130] = {};
	byte _upcomActions[90] = {};
	UpcomPanel::ChamberBand _upcomChamberBand;
	void sweepUpcomChamber();
	void teleportUpcomAlien();
	byte _flightButtons = 0;
	int _flightMousePendingX = 0, _flightMousePendingY = 0;
	uint32 _flightPacketAt = 0;
	int _flightMouseX = 110, _flightMouseY = 56, _flightMouseFraction = 0;
	uint32 _flightNextFrame = 0;
	uint32 _crashStart = 0;
	uint _crashFrame = 0;
	byte _flightBackup[28120];
	bool _replyShowsOorxx = false;
	byte _flightBackupTail[152] = {};
	bool runHyperspace();
	void travelCountdown(uint phase);
	void revealArrival();
	bool _fromMap = false;
	void startGeophoto();
	void updateGeophoto(uint32 now);
	void exitGeophoto();
	void showGeophotoPalette();
	bool scanHit(uint32 address) const;
	void drawScanPass();
	void runDestruction();
	void advancePalette();
	void waitDestruct(uint32 start, uint32 cycles);
	uint16 waitPoints(uint phase);
	void makeDestructImage(byte *image, byte *field, byte *pattern, uint16 midpoint, uint phase);
	void finishPlanetView();
	PaletteRaster _raster;
	uint32 _paletteEpoch, _paletteFrames;
	byte _rasterColors[2048], _rasterDelays[40];
	bool _destroyQueued, _emptyView, _paletteActive;
	byte _planetState[124], _planetColors[64];
	byte _terrain[0x4145], _packedPlanet[4944], _depthPoints[3072], _depthState[28];
	uint _renderPoint, _planetFrames;
	bool _planetActive;
	Planet::RenderPacer _planetPacer;
	Geophoto _scan;
	bool _scanQueued = false, _scanActive = false, _scanExit = false;
	uint32 _scanTime = 0;
	uint64 _scanWork = 0;
	uint _scanRows = 0;
	bool _scanSampled = false;
};
} // namespace CBlood
#endif

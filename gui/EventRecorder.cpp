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


#include "gui/EventRecorder.h"

#ifdef ENABLE_EVENTRECORDER

namespace Common {
DECLARE_SINGLETON(GUI::EventRecorder);
}

#include "common/debug-channels.h"
#include "engines/engine.h"
#include "backends/timer/sdl/sdl-timer.h"
#include "backends/mixer/mixer.h"
#include "common/config-manager.h"
#include "common/file.h"
#include "common/md5.h"
#include "gui/gui-manager.h"
#include "gui/widget.h"
#include "gui/onscreendialog.h"
#include "common/random.h"
#include "common/savefile.h"
#include "common/textconsole.h"
#include "graphics/paletteman.h"
#include "graphics/thumbnail.h"
#include "image/bmp.h"
#include "image/png.h"
#include "graphics/surface.h"
#include "graphics/scaler.h"

#ifdef USE_IMGUI
#include "backends/imgui/imgui.h"
#include "backends/imgui/IconsMaterialSymbols.h"
#endif

namespace GUI {


const int kMaxRecordsNames = 0x64;
const uint32 kIdleStallMillis = 200;
const uint32 kIdleStallPolls = 1000;
const int kDefaultScreenshotPeriod = 60000;
const uint kMaxRepeatedMillis = 1000;

EventRecorder::EventRecorder() {
	_timerManager = nullptr;
	_recordMode = kPassthrough;
	_fakeMixerManager = nullptr;
	_initialized = false;
	_needRedraw = false;
	_processingMillis = false;
	_fastPlayback = false;
	_lastTimeDate.tm_sec = 0;
	_lastTimeDate.tm_min = 0;
	_lastTimeDate.tm_hour = 0;
	_lastTimeDate.tm_mday = 0;
	_lastTimeDate.tm_mon = 0;
	_lastTimeDate.tm_year = 0;
	_lastTimeDate.tm_wday = 0;

	_fakeTimer = 0;
	_savedState = false;
	_acquireCount = 0;
	_recordModalDialog = false;
	_needcontinueGame = false;
	_temporarySlot = 0;
	_realSaveManager = nullptr;
	_realMixerManager = nullptr;
	_controlPanel = nullptr;
	_lastMillis = 0;
	_lastMixerTime = 0;
	_lastScreenshotTime = 0;
	_screenshotPeriod = 0;
	_repeatedMillis = 0;
	_playbackFile = nullptr;
	_recordFile = nullptr;
	_playbackQuitPosted = false;
	_playbackQuitPending = false;
	_inWarpMouse = false;
	_deliveringRecordedEvent = false;
	_redrawControlPanel = true;
}

EventRecorder::~EventRecorder() {
	delete _timerManager;
}

void EventRecorder::deinit() {
	if (!_initialized) {
		return;
	}
	setFileHeader();
	_needRedraw = false;
	_initialized = false;
	_recordMode = kPassthrough;
	delete _fakeMixerManager;
	_fakeMixerManager = nullptr;
	if (_controlPanel) {
		_controlPanel->close();
		delete _controlPanel;
		_controlPanel = nullptr;
	}
	debugC(1, kDebugLevelEventRec, "playback:action=stopplayback");
	Common::EventDispatcher *eventDispatcher = g_system->getEventManager()->getEventDispatcher();
	eventDispatcher->unregisterSource(this);
	eventDispatcher->ignoreSources(false);
	_recordMode = kPassthrough;
	if (_playbackFile) {
		_playbackFile->close();
		delete _playbackFile;
		_playbackFile = nullptr;
	}
	if (_recordFile) {
		_recordFile->close();
		delete _recordFile;
		_recordFile = nullptr;
	}
	switchMixer();
	switchTimerManagers();
	DebugMan.disableDebugChannel("EventRec");
}

void EventRecorder::updateFakeTimer(uint32 millis) {
	uint32 millisDelay = millis - _lastMillis;
	_lastMillis = millis;
	_fakeTimer += millisDelay;
	// _controlPanel is null when the ImGui interface is used instead of the legacy OSD
	if (_controlPanel && _controlPanel->setReplayedTime(_fakeTimer))
		_redrawControlPanel = true;
}

void EventRecorder::processTimeAndDate(TimeDate &td, bool skipRecord) {
	if (!_initialized) {
		return;
	}
	if ((_recordMode == kRecorderPlayback || _recordMode == kRecorderUpdate) && _nextEvent.type == Common::EVENT_QUIT) {
		postPlaybackQuit();
		return;
	}
	if (skipRecord) {
		td = _lastTimeDate;
		return;
	}
	Common::RecorderEvent timeDateEvent;
	if (_recordMode == kRecorderRecord) {
		timeDateEvent.recordedtype = Common::kRecorderEventTypeTimeDate;
		timeDateEvent.timeDate = td;
		_lastTimeDate = td;
		_recordFile->writeEvent(timeDateEvent);
	}
	if ((_recordMode == kRecorderPlayback) || (_recordMode == kRecorderUpdate)) {
		if (_nextEvent.recordedtype != Common::kRecorderEventTypeTimeDate) {
			// just re-use any previous date time value
			td = _lastTimeDate;
			if (_recordMode == kRecorderUpdate) {
				// if we make it to here, we're expecting there to be an event in the file
				// so add one to the updated recording
				debug(3, "inserting additional timedate event");
				timeDateEvent.recordedtype = Common::kRecorderEventTypeTimeDate;
				timeDateEvent.timeDate = td;
				_recordFile->writeEvent(timeDateEvent);
			}
			return;
		}
		_lastTimeDate = _nextEvent.timeDate;
		td = _lastTimeDate;
		debug(3, "timedate event");

		if (_recordMode == kRecorderUpdate) {
			// copy the event to the updated recording
			timeDateEvent.recordedtype = Common::kRecorderEventTypeTimeDate;
			timeDateEvent.timeDate = td;
			_recordFile->writeEvent(timeDateEvent);
		}

		_nextEvent = _playbackFile->getNextEvent();
	}
	if (_recordMode == kRecorderPlaybackPause)
		td = _lastTimeDate;
}

void EventRecorder::processMillis(uint32 &millis, bool skipRecord) {
	if (!_initialized) {
		return;
	}
	if ((_recordMode == kRecorderPlayback || _recordMode == kRecorderUpdate) && _nextEvent.type == Common::EVENT_QUIT) {
		postPlaybackQuit();
		return;
	}
	if (skipRecord || _processingMillis) {
		millis = _fakeTimer;
		return;
	}
	// to prevent calling this recursively
	if (_recordMode == kRecorderPlaybackPause) {
		millis = _fakeTimer;
	}
	Common::RecorderEvent timerEvent;
	switch (_recordMode) {
	case kRecorderRecord:
		updateFakeTimer(millis);
		updateSubsystems();
		// Engines that quantize absolute time need the same clock origin during
		// recording and playback, not just the same elapsed intervals.
		millis = _fakeTimer;
		timerEvent.recordedtype = Common::kRecorderEventTypeTimer;
		timerEvent.time = _fakeTimer;
		_recordFile->writeEvent(timerEvent);
		_timerManager->handler();
		break;
	case kRecorderUpdate: // fallthrough
	case kRecorderPlayback:
		// A loop of the game which only waits for the time would never get past a recorded poll or
		// screen update. There is always a new time after the loop has asked often enough.
		if (_recordMode == kRecorderPlayback && (_nextEvent.recordedtype == Common::kRecorderEventTypePoll ||
				_nextEvent.recordedtype == Common::kRecorderEventTypeScreenUpdate)) {
			if (++_repeatedMillis > kMaxRepeatedMillis)
				_nextEvent = _playbackFile->getNextEvent();
		} else {
			_repeatedMillis = 0;
		}

		if (_nextEvent.recordedtype != Common::kRecorderEventTypeTimer) {
			// just re-use any previous millis value
			// this might happen if you have EventSource instances registered, that
			// are querying the millis by themselves, too. If the EventRecorder::poll
			// is registered and thus dispatched after those EventSource instances, it
			// might look like it ran out-of-sync.
			millis = _fakeTimer;
			if (_recordMode == kRecorderUpdate) {
				// if we make it to here, we're expecting there to be an event in the file
				// so add one to the updated recording
				debug(3, "inserting additional timer event");
				timerEvent.recordedtype = Common::kRecorderEventTypeTimer;
				timerEvent.time = _fakeTimer;
				_recordFile->writeEvent(timerEvent);
			}
			return;
		}
		_processingMillis = true;
		_fakeTimer = _nextEvent.time;
		millis = _fakeTimer;
		if (_recordMode == kRecorderUpdate) {
			// copy the event to the updated recording
			timerEvent.recordedtype = Common::kRecorderEventTypeTimer;
			timerEvent.time = _fakeTimer;
			_recordFile->writeEvent(timerEvent);
		}
		updateSubsystems();
		_nextEvent = _playbackFile->getNextEvent();
		_timerManager->handler();
		if (_controlPanel && _controlPanel->setReplayedTime(_fakeTimer))
			_redrawControlPanel = true;
		_processingMillis = false;
		break;
	case kRecorderPlaybackPause:
		millis = _fakeTimer;
		break;
	default:
		break;
	}
}

bool EventRecorder::processDelayMillis() {
	return !_initialized || !_fastPlayback;
}

bool EventRecorder::processAutosave() {
	return _recordMode == kPassthrough;
}

void EventRecorder::processScreenUpdate() {
	if (!_initialized) {
		return;
	}

	Common::RecorderEvent screenUpdateEvent;
	switch (_recordMode) {
	case kRecorderRecord:
		updateSubsystems();
		screenUpdateEvent.recordedtype = Common::kRecorderEventTypeScreenUpdate;
		screenUpdateEvent.time = _fakeTimer;
		_recordFile->writeEvent(screenUpdateEvent);
		takeScreenshot();
		_timerManager->handler();
		break;
	case kRecorderUpdate: // fallthrough
	case kRecorderPlayback:
		if (_nextEvent.type == Common::EVENT_QUIT) {
			postPlaybackQuit();
			return;
		}
		// if the next event isn't a screen update, fast forward until we find one.
		if (_nextEvent.recordedtype != Common::kRecorderEventTypeScreenUpdate) {
			int numSkipped = 0;
			while (true) {
				// Script input is not skipped over, pollEvent() delivers it
				if (_nextEvent.recordedtype == Common::kRecorderEventTypeRawInput)
					return;
				_nextEvent = _playbackFile->getNextEvent();
				if (_nextEvent.type == Common::EVENT_QUIT) {
					postPlaybackQuit();
					return;
				}
				numSkipped += 1;
				if (_nextEvent.recordedtype == Common::kRecorderEventTypeScreenUpdate) {
					warning("Skipped %d events to get to the next screen update at %d", numSkipped, _nextEvent.time);
					break;
				}
			}
		}
		_processingMillis = true;
		_fakeTimer = _nextEvent.time;
		_repeatedMillis = 0;

		updateSubsystems();
		_nextEvent = _playbackFile->getNextEvent();
		if (_recordMode == kRecorderUpdate) {
			// write event to the updated file and update screenshot if necessary
			screenUpdateEvent.recordedtype = Common::kRecorderEventTypeScreenUpdate;
			screenUpdateEvent.time = _fakeTimer;
			_recordFile->writeEvent(screenUpdateEvent);
			takeScreenshot();
		}
		_timerManager->handler();
		if (_controlPanel && _controlPanel->setReplayedTime(_fakeTimer))
			_redrawControlPanel = true;
		_processingMillis = false;
		break;
	default:
		break;
	}
}

bool EventRecorder::shouldSkipFrame() const {
	if (!_initialized || !_fastPlayback || _recordMode != kRecorderPlayback || _acquireCount)
		return false;

	// getMillis() follows the recording. Limit display refreshes using real time.
	return !_playbackQuitPosted && _nextEvent.type != Common::EVENT_QUIT && _lastPresentTime &&
		(uint32)(SDL_GetTicks() - _lastPresentTime) < 1000 / 60;
}

bool EventRecorder::checkForKeyCode(const Common::Event &event) {
	if ((event.type == Common::EVENT_KEYDOWN) && (event.kbd.flags & Common::KBD_CTRL) && (event.kbd.keycode == Common::KEYCODE_p) && (!event.kbdRepeat)) {
		togglePause();
		return true;
	}
	return false;
}

bool EventRecorder::pollEvent(Common::Event &ev) {
	if (((_recordMode != kRecorderPlayback) &&
		(_recordMode != kRecorderUpdate)) ||
		!_initialized)
		return false;

	// Stays set while the delivered event is dispatched, mapping can turn it into several
	_deliveringRecordedEvent = false;
	_deliveringRawInput = false;

	if (_nextEvent.type == Common::EVENT_QUIT) {
		postPlaybackQuit();
		_nextEvent.type = Common::EVENT_INVALID;
	}
	if (_playbackQuitPending) {
		// Events from the other sources do not reach the game during playback, so deliver the quit from here
		_playbackQuitPending = false;
		ev = Common::Event();
		ev.type = Common::EVENT_QUIT;
		_deliveringRecordedEvent = true;
		return true;
	}
	if (_nextEvent.recordedtype == Common::kRecorderEventTypeTimer
	 || _nextEvent.recordedtype == Common::kRecorderEventTypeTimeDate
	 || _nextEvent.recordedtype == Common::kRecorderEventTypeScreenUpdate
	 || _nextEvent.recordedtype == Common::kRecorderEventTypePoll
	 || _nextEvent.type == Common::EVENT_INVALID) {
		return false;
	}

	ev = _nextEvent;
	_deliveringRawInput = _nextEvent.recordedtype == Common::kRecorderEventTypeRawInput;
	_nextEvent = _playbackFile->getNextEvent();
	_deliveringRecordedEvent = true;
	if (Common::isMouseEvent(ev))
		ev.mouse = playbackMousePosition(ev.mouse);
	switch (ev.type) {
	case Common::EVENT_MOUSEMOVE:
	case Common::EVENT_LBUTTONDOWN:
	case Common::EVENT_LBUTTONUP:
	case Common::EVENT_RBUTTONDOWN:
	case Common::EVENT_RBUTTONUP:
	case Common::EVENT_WHEELUP:
	case Common::EVENT_WHEELDOWN:
		_inWarpMouse = true;
		g_system->warpMouse(ev.mouse.x, ev.mouse.y);
		_inWarpMouse = false;
		break;
	default:
		break;
	}
	return true;
}

// A recorded position in the current screen size: the first pixel that maps back to it
Common::Point EventRecorder::playbackMousePosition(const Common::Point &mouse) const {
	const Common::PlaybackFile::PlaybackFileHeader &header = _playbackFile->getHeader();
	const int width = g_system->getWidth();
	const int height = g_system->getHeight();
	if (header.screenWidth <= 0 || header.screenHeight <= 0 || (header.screenWidth == width && header.screenHeight == height))
		return mouse;
	return Common::Point(MIN((mouse.x * width + header.screenWidth - 1) / header.screenWidth, width - 1),
	                     MIN((mouse.y * height + header.screenHeight - 1) / header.screenHeight, height - 1));
}

void EventRecorder::writeGameEvent(const Common::Event &ev) {
	Common::RecorderEvent e(ev);
	e.recordedtype = Common::kRecorderEventTypeNormal;
	e.time = _fakeTimer;
	if (Common::isMouseEvent(ev) && g_system->getWidth() > 0 && g_system->getHeight() > 0) {
		// Engines that support arbitrary resolutions may change the screen size while recording
		Common::PlaybackFile::PlaybackFileHeader &header = _recordFile->getHeader();
		if (header.screenWidth <= 0 || header.screenHeight <= 0) {
			header.screenWidth = g_system->getWidth();
			header.screenHeight = g_system->getHeight();
		}
		e.mouse.x = ev.mouse.x * header.screenWidth / g_system->getWidth();
		e.mouse.y = ev.mouse.y * header.screenHeight / g_system->getHeight();
	}
	_recordFile->writeEvent(e);
}

void EventRecorder::postPlaybackQuit() {
	if (_playbackQuitPosted)
		return;

	_playbackQuitPosted = true;
	_playbackQuitPending = true;
	_nextEvent.type = Common::EVENT_INVALID;
	debugC(1, kDebugLevelEventRec, "playback:action=post-quit reason=EOF");
}

void EventRecorder::switchFastMode() {
	if (_recordMode == kRecorderPlaybackPause || _recordMode == kRecorderPlayback || _recordMode == kRecorderUpdate) {
		setFastPlayback(!_fastPlayback);
	}
}

void EventRecorder::togglePause() {
	RecordMode oldState;
	switch (_recordMode) {
	case kRecorderPlayback:
	case kRecorderRecord:
	case kRecorderUpdate:
		oldState = _recordMode;
		_recordMode = kRecorderPlaybackPause;
		if (_controlPanel)
			_controlPanel->runModal();
		_redrawControlPanel = true;
		_recordMode = oldState;
		_initialized = true;
		break;
	case kRecorderPlaybackPause:
		if (_controlPanel)
			_controlPanel->close();
		break;
	default:
		break;
	}
}

void EventRecorder::RegisterEventSource() {
	g_system->getEventManager()->getEventDispatcher()->registerObserver(this, Common::EventManager::kEventRecorderPriority, false, true);
}

uint32 EventRecorder::getRandomSeed(const Common::String &name) {
	// Consume the same date and timer queries as recording before restoring
	// the saved seed, otherwise they block subsequent playback events.
	uint32 result = Common::RandomSource::generateNewSeed();
	if (_recordMode == kRecorderPlayback) {
		return _playbackFile->getHeader().randomSourceRecords[name];
	}
	if (_recordMode == kRecorderRecord) {
		_recordFile->getHeader().randomSourceRecords[name] = result;
	}
	return result;
}

Common::String EventRecorder::generateRecordFileName(const Common::String &target) {
	Common::String pattern(target + ".r??");
	Common::StringArray files = g_system->getSavefileManager()->listSavefiles(pattern);
	for (int i = 0; i < kMaxRecordsNames; ++i) {
		Common::String recordName = Common::String::format("%s.r%02d", target.c_str(), i);
		if (find(files.begin(), files.end(), recordName) != files.end()) {
			continue;
		}
		return recordName;
	}
	return "";
}

void EventRecorder::setFastPlayback(bool fastPlayback) {
	_lastPresentTime = 0;
	_fastPlayback = fastPlayback;
}

void EventRecorder::init(const Common::String &recordFileName, RecordMode mode) {
	_fakeMixerManager = new NullMixerManager();
	_fakeMixerManager->init();
	_fakeMixerManager->suspendAudio();
	_fakeTimer = 0;
	_lastMixerTime = 0;
	_playbackQuitPosted = false;
	_playbackQuitPending = false;
	_lastMillis = g_system->getMillis();
	_lastScreenshotTime = 0;
	_recordMode = mode;
	_needcontinueGame = false;
	_fastPlayback = false;
	if (ConfMan.hasKey("disable_display")) {
		DebugMan.enableDebugChannel("EventRec");
		gDebugLevel = 1;
	}
	if ((_recordMode == kRecorderPlayback) || (_recordMode == kRecorderUpdate)) {
		debugC(1, kDebugLevelEventRec, "playback:action=\"Load file\" filename=%s", recordFileName.c_str());
		Common::EventDispatcher *eventDispatcher = g_system->getEventManager()->getEventDispatcher();
		eventDispatcher->clearEvents();
		// The other sources are still read, for the playback controls: notifyEvent() keeps
		// their events from the game
		eventDispatcher->registerSource(this, false);
	}
	_screenshotPeriod = ConfMan.getInt("screenshot_period");
	if (_screenshotPeriod == 0) {
		_screenshotPeriod = kDefaultScreenshotPeriod;
	}
	_controlPanel = nullptr;
	if (!openRecordFile(recordFileName)) {
		deinit();
		error("playback:action=error reason=\"Record file loading error\"");
		return;
	}

	if (shouldShowControlPanel()) {
		if (_recordMode != kPassthrough) {
			_controlPanel = new GUI::OnScreenDialog(_recordMode == kRecorderRecord);
			_controlPanel->reflowLayout();
		}
	}
	if ((_recordMode == kRecorderPlayback) || (_recordMode == kRecorderUpdate)) {
		applyPlaybackSettings();
		_nextEvent = _playbackFile->getNextEvent();
	}
	if ((_recordMode == kRecorderRecord) || (_recordMode == kRecorderUpdate)) {
		getConfig();
	}
	if (_recordMode == kRecorderRecord) {
		// Match playback behavior: startup warning confirmations are not recorded.
		ConfMan.setBool("enable_unsupported_game_warning", false, ConfMan.kTransientDomain);
	}

	switchMixer();
	switchTimerManagers();
	_needRedraw = true;
	_redrawControlPanel = true;
	_initialized = true;
}


/**
 * Opens or creates file depend of recording mode.
 *
 * @param id of recording or playing back game
 * @return true in case of success, false in case of error
 */
bool EventRecorder::openRecordFile(const Common::String &fileName) {
	bool result;
	switch (_recordMode) {
	case kRecorderRecord:
		_recordFile = new Common::PlaybackFile();
		return _recordFile->openWrite(fileName);
	case kRecorderPlayback:
		_recordMode = kPassthrough;
		_playbackFile = new Common::PlaybackFile();
		result = _playbackFile->openRead(fileName);
		_recordMode = kRecorderPlayback;
		return result;
	case kRecorderUpdate:
		_recordMode = kPassthrough;
		_playbackFile = new Common::PlaybackFile();
		result = _playbackFile->openRead(fileName);
		_recordMode = kRecorderUpdate;
		_recordFile = new Common::PlaybackFile();
		result &= _recordFile->openWrite(fileName + ".new");
		return result;
	default:
		return false;
	}
	return true;
}

bool EventRecorder::checkGameHash(const ADGameDescription *gameDesc) {
	if (_playbackFile->getHeader().hashRecords.size() == 0) {
		warning("Engine doesn't contain description table, skipping hash check");
		return true;
	}
	for (const ADGameFileDescription *fileDesc = gameDesc->filesDescriptions; fileDesc->fileName; fileDesc++) {
		if (fileDesc->md5 == nullptr)
			continue;

		if (_playbackFile->getHeader().hashRecords.find(fileDesc->fileName) == _playbackFile->getHeader().hashRecords.end()) {
			warning("MD5 hash for file %s not found in record file", fileDesc->fileName);
			debugC(1, kDebugLevelEventRec, "playback:action=\"Check game hash\" filename=%s filehash=%s storedhash=\"\" result=different", fileDesc->fileName, fileDesc->md5);
			return false;
		}
		if (_playbackFile->getHeader().hashRecords[fileDesc->fileName] != fileDesc->md5) {
			warning("Incorrect version of game file %s. Stored MD5 is %s. MD5 of loaded game is %s", fileDesc->fileName, _playbackFile->getHeader().hashRecords[fileDesc->fileName].c_str(), fileDesc->md5);
			debugC(1, kDebugLevelEventRec, "playback:action=\"Check game hash\" filename=%s filehash=%s storedhash=%s result=different", fileDesc->fileName, fileDesc->md5, _playbackFile->getHeader().hashRecords[fileDesc->fileName].c_str());
			return false;
		}
		debugC(1, kDebugLevelEventRec, "playback:action=\"Check game hash\" filename=%s filehash=%s storedhash=%s result=equal", fileDesc->fileName, fileDesc->md5, _playbackFile->getHeader().hashRecords[fileDesc->fileName].c_str());
	}
	return true;
}

void EventRecorder::registerMixerManager(MixerManager *mixerManager) {
	_realMixerManager = mixerManager;
}

void EventRecorder::switchMixer() {
	if (_recordMode == kPassthrough) {
		_realMixerManager->resumeAudio();
	} else {
		_realMixerManager->suspendAudio();
		_fakeMixerManager->resumeAudio();
	}
}

MixerManager *EventRecorder::getMixerManager() {
	if (_recordMode == kPassthrough) {
		return _realMixerManager;
	} else {
		return _fakeMixerManager;
	}
}

void EventRecorder::getConfigFromDomain(const Common::ConfigManager::Domain *domain) {
	for (Common::ConfigManager::Domain::const_iterator entry = domain->begin(); entry!= domain->end(); ++entry) {
		_recordFile->getHeader().settingsRecords[entry->_key] = entry->_value;
	}
}

void EventRecorder::getConfig() {
	_recordFile->getHeader().settingsRecords["double_click_time"] = Common::String::format("%u", static_cast<unsigned int>(g_system->getDoubleClickTime()));

	getConfigFromDomain(ConfMan.getDomain(ConfMan.kApplicationDomain));
	getConfigFromDomain(ConfMan.getActiveDomain());
	_recordFile->getHeader().settingsRecords["save_slot"] = ConfMan.get("save_slot");
}


void EventRecorder::applyPlaybackSettings() {
	for (Common::StringMap::const_iterator i = _playbackFile->getHeader().settingsRecords.begin(); i != _playbackFile->getHeader().settingsRecords.end(); ++i) {
		if (_recordMode == kRecorderUpdate) {
			// copy the header values to the new recording
			_recordFile->getHeader().settingsRecords[i->_key] = i->_value;
		}

		Common::String currentValue = ConfMan.get(i->_key);
		if (currentValue != i->_value) {
			ConfMan.set(i->_key, i->_value, ConfMan.kTransientDomain);
			debugC(1, kDebugLevelEventRec, "playback:action=\"Apply settings\" key=%s storedvalue=%s currentvalue=%s result=different", i->_key.c_str(), i->_value.c_str(), currentValue.c_str());
		} else {
			debugC(1, kDebugLevelEventRec, "playback:action=\"Apply settings\" key=%s storedvalue=%s currentvalue=%s result=equal", i->_key.c_str(), i->_value.c_str(), currentValue.c_str());
		}
	}
	removeDifferentEntriesInDomain(ConfMan.getDomain(ConfMan.kApplicationDomain));
	removeDifferentEntriesInDomain(ConfMan.getActiveDomain());

	// Startup warning confirmations are not recorded, and playback blocks live input.
	ConfMan.setBool("enable_unsupported_game_warning", false, ConfMan.kTransientDomain);
}

void EventRecorder::removeDifferentEntriesInDomain(Common::ConfigManager::Domain *domain) {
	for (Common::ConfigManager::Domain::const_iterator entry = domain->begin(); entry!= domain->end(); ++entry) {
		if (_playbackFile->getHeader().settingsRecords.find(entry->_key) == _playbackFile->getHeader().settingsRecords.end()) {
			debugC(1, kDebugLevelEventRec, "playback:action=\"Apply settings\" checksettings:key=%s storedvalue=%s currentvalue="" result=different", entry->_key.c_str(), entry->_value.c_str());
			domain->erase(entry->_key);
		}
	}
}

DefaultTimerManager *EventRecorder::getTimerManager() {
	return _timerManager;
}

void EventRecorder::registerTimerManager(DefaultTimerManager *timerManager) {
	_timerManager = timerManager;
}

void EventRecorder::switchTimerManagers() {
	delete _timerManager;
	if (_recordMode == kPassthrough) {
		_timerManager = new SdlTimerManager();
	} else {
		_timerManager = new DefaultTimerManager();
	}
}

void EventRecorder::updateSubsystems() {
	if (_recordMode == kPassthrough) {
		return;
	}
	// The fake mixer follows the recorded time: a sound ends at the same time
	// in every run, however often the engine asks for its state.
	const int32 elapsed = (int32)(_fakeTimer - _lastMixerTime);
	if (elapsed <= 0) {
		return;
	}
	_lastMixerTime = _fakeTimer;
	RecordMode oldRecordMode = _recordMode;
	_recordMode = kPassthrough;
	_fakeMixerManager->advance(elapsed);
	_recordMode = oldRecordMode;
}

void EventRecorder::notifyPoll() {
	_deliveringRecordedEvent = false;
	if (!_initialized)
		return;

	// Preserve empty polls as well: input received during an audio wait must not
	// be replayed by an earlier poll before the engine enters that wait.
	if ((_recordMode == kRecorderPlayback || _recordMode == kRecorderUpdate) &&
			_nextEvent.recordedtype == Common::kRecorderEventTypePoll) {
		_fakeTimer = _nextEvent.time;
		_repeatedMillis = 0;
		updateSubsystems();
		_nextEvent = _playbackFile->getNextEvent();
	}

	// A loop that only polls and sleeps, as video players do, never reads the clock: once the recorded time
	// has stood still for a while, let it pass record by record
	if (_recordMode == kRecorderPlayback) {
		const uint32 now = SDL_GetTicks();
		if (_fakeTimer != _idleClock) {
			_idleClock = _fakeTimer;
			_idleSince = now;
			_idlePolls = 0;
		} else if (++_idlePolls >= kIdleStallPolls && now - _idleSince >= kIdleStallMillis) {
			if (_nextEvent.recordedtype == Common::kRecorderEventTypeTimer) {
				uint32 millis = 0;
				processMillis(millis, false);
			} else if (_nextEvent.recordedtype == Common::kRecorderEventTypeScreenUpdate) {
				processScreenUpdate();
			}
			_idleClock = _fakeTimer;
		}
	}

	// A loop may only poll and sleep, as video players do: time has to pass there too
	if (_recordMode == kRecorderRecord) {
		updateFakeTimer(SDL_GetTicks());
		updateSubsystems();
	}

	if (_recordMode == kRecorderRecord || _recordMode == kRecorderUpdate) {
		Common::RecorderEvent event;
		event.recordedtype = Common::kRecorderEventTypePoll;
		event.time = _fakeTimer;
		_recordFile->writeEvent(event);
	}
}

// The user's own input during playback: it controls the playback and does not reach the game
bool EventRecorder::notifyUserEventInPlayback(const Common::Event &ev) {
	checkForKeyCode(ev);
	if (_controlPanel) {
		Common::Event evt = ev;
		evt.mouse.x = evt.mouse.x * (g_system->getOverlayWidth() / g_system->getWidth());
		evt.mouse.y = evt.mouse.y * (g_system->getOverlayHeight() / g_system->getHeight());
		g_gui.processEvent(evt, _controlPanel);
		_redrawControlPanel = true;
	}
	// Closing the window or the panel's stop button end the playback
	return ev.type != Common::EVENT_QUIT && ev.type != Common::EVENT_RETURN_TO_LAUNCHER;
}

bool EventRecorder::notifyEvent(const Common::Event &ev) {
	if (!_initialized && _recordMode != kRecorderPlaybackPause)
		return false;

	const bool playingBack = _recordMode == kRecorderPlayback || _recordMode == kRecorderUpdate;
	if (playingBack && !_deliveringRecordedEvent)
		return notifyUserEventInPlayback(ev);

	// A recorded Ctrl+P paused the recording, not its playback. The one that ends a pause of the
	// playback stays out of the game.
	if (!playingBack && checkForKeyCode(ev) && _recordMode == kRecorderPlaybackPause)
		return true;
	Common::Event evt = ev;
	evt.mouse.x = evt.mouse.x * (g_system->getOverlayWidth() / g_system->getWidth());
	evt.mouse.y = evt.mouse.y * (g_system->getOverlayHeight() / g_system->getHeight());

	if (isImGuiRecorderEnabled()) {
		if (_recordMode == kRecorderPlaybackPause)
			return false;

		if (_recordMode == kRecorderRecord || _recordMode == kRecorderUpdate)
			writeGameEvent(ev);
		return false;
	}

	switch (_recordMode) {
	case kRecorderUpdate:
	case kRecorderPlayback:
		if (evt.type == Common::EVENT_SCREEN_CHANGED && _controlPanel)
			g_gui.processEvent(evt, _controlPanel);
		break;

	case kRecorderRecord: {
		if (_controlPanel) {
			g_gui.processEvent(evt, _controlPanel);
			_redrawControlPanel = true;
		}
		
		if (_controlPanel && ((evt.type == Common::EVENT_LBUTTONDOWN) || (evt.type == Common::EVENT_LBUTTONUP) || (evt.type == Common::EVENT_MOUSEMOVE)) && _controlPanel->isMouseOver())
			return true;

		writeGameEvent(ev);
		return false;
	}

	case kRecorderPlaybackPause: {
		if (_controlPanel) {
			Common::Event dialogEvent = _controlPanel->isEditDlgVisible() ? ev : evt;
			g_gui.processEvent(dialogEvent, _controlPanel->getActiveDlg());
			_redrawControlPanel = true;
			if (((dialogEvent.type == Common::EVENT_LBUTTONDOWN) || (dialogEvent.type == Common::EVENT_LBUTTONUP) || (dialogEvent.type == Common::EVENT_MOUSEMOVE)) && _controlPanel->isMouseOver())
				return true;
		}
		return false;
	}
	default:
		break;
	}

	// Default behavior for Update/Playback when not handled above
	if (_recordMode == kRecorderUpdate)
		writeGameEvent(ev);

	return false;
}

void EventRecorder::setGameMd5(const ADGameDescription *gameDesc) {
	for (const ADGameFileDescription *fileDesc = gameDesc->filesDescriptions; fileDesc->fileName; fileDesc++) {
		if (fileDesc->md5 != nullptr) {
			_recordFile->getHeader().hashRecords[fileDesc->fileName] = fileDesc->md5;
		}
	}
}

void EventRecorder::processGameDescription(const ADGameDescription *desc) {
	if ((_recordMode == kRecorderRecord) || (_recordMode == kRecorderUpdate)) {
		setGameMd5(desc);
	}
	if (((_recordMode == kRecorderPlayback) || (_recordMode == kRecorderUpdate)) && !checkGameHash(desc)) {
		deinit();
		error("playback:action=error reason=\"\"");
	}
}

void EventRecorder::deleteRecord(const Common::String& fileName) {
	g_system->getSavefileManager()->removeSavefile(fileName);
}

void EventRecorder::takeScreenshot() {
	if ((_fakeTimer - _lastScreenshotTime) > _screenshotPeriod) {
		Graphics::Surface screen;
		uint8 md5[16];
		if (grabScreenAndComputeMD5(screen, md5)) {
			_lastScreenshotTime = _fakeTimer;
			_recordFile->saveScreenShot(screen, md5);
			screen.free();
		}
	}
}

bool EventRecorder::grabScreenAndComputeMD5(Graphics::Surface &screen, uint8 md5[16]) {
	if (!createScreenShot(screen)) {
		warning("Can't save screenshot");
		return false;
	}
	Common::MemoryReadStream bitmapStream((const byte*)screen.getPixels(), screen.w * screen.h * screen.format.bytesPerPixel);
	computeStreamMD5(bitmapStream, md5);
	return true;
}

void EventRecorder::processScreenshotCommand(const Common::String &name) {
	if (!_initialized) {
		warning("Screenshot '%s' requested before the playback started, skipping", name.c_str());
		return;
	}
	if (_recordMode == kRecorderUpdate) {
		warning("Screenshot commands are not preserved in the updated record file");
	}
	bool result = saveNamedScreenshot(name);
	debugC(1, kDebugLevelEventRec, "playback:action=\"Save screenshot\" filename=%s result=%s", name.c_str(), result ? "success" : "fail");
}

void EventRecorder::processOverlayScreenshotCommand(const Common::String &name) {
	if (!_initialized) {
		warning("Overlay screenshot '%s' requested before the playback started, skipping", name.c_str());
		return;
	}
	bool result = saveNamedScreenshot(name, true);
	debugC(1, kDebugLevelEventRec, "playback:action=\"Save overlay screenshot\" filename=%s result=%s", name.c_str(), result ? "success" : "fail");
}

void EventRecorder::processModalCommand(const Common::String &state) {
	if (state != "on" && state != "off") {
		warning("Unknown modal command '%s' (on or off)", state.c_str());
		return;
	}
	setRecordModalDialog(state == "on");
	debugC(1, kDebugLevelEventRec, "playback:action=\"Modal dialogs\" state=%s", state.c_str());
}

bool EventRecorder::saveNamedScreenshot(const Common::String &name, bool overlay) {
	if (name.empty() || name.contains('/') || name.contains('\\')) {
		warning("Invalid screenshot name '%s'", name.c_str());
		return false;
	}

#ifdef USE_PNG
	const char *extension = ".png";
#else
	const char *extension = ".bmp";
#endif
	Common::String fileName = name;
	if (!fileName.hasSuffixIgnoreCase(extension))
		fileName += extension;

	Common::DumpFile out;
	if (!out.open(ConfMan.getPath("screenshotpath").appendComponent(fileName))) {
		warning("Could not create screenshot '%s'", fileName.c_str());
		return false;
	}

	if (overlay) {
		Graphics::Surface surface;
		surface.create(g_system->getOverlayWidth(), g_system->getOverlayHeight(), g_system->getOverlayFormat());
		g_system->grabOverlay(surface);
		byte noPalette[256 * 3] = {};
#ifdef USE_PNG
		bool done = Image::writePNG(out, surface, noPalette);
#else
		bool done = Image::writeBMP(out, surface, noPalette);
#endif
		surface.free();
		return done;
	}

	Graphics::Surface *screen = g_system->lockScreen();
	if (!screen) {
		return false;
	}

	byte palette[256 * 3];
	if (screen->format.bytesPerPixel == 1)
		g_system->getPaletteManager()->grabPalette(palette, 0, 256);

#ifdef USE_PNG
	bool result = Image::writePNG(out, *screen, palette);
#else
	bool result = Image::writeBMP(out, *screen, palette);
#endif
	g_system->unlockScreen();
	return result;
}

Common::SeekableReadStream *EventRecorder::processSaveStream(const Common::String &fileName) {
	Common::InSaveFile *saveFile;
	switch (_recordMode) {
	case kRecorderPlayback:
		// The record has only the files which were there before
		if (_fakeSaveManager.isWritten(fileName))
			return _fakeSaveManager.DefaultSaveFileManager::openForLoading(fileName);

		debugC(1, kDebugLevelEventRec, "playback:action=\"Process save file\" filename=%s len=%d", fileName.c_str(), _playbackFile->getHeader().saveFiles[fileName].size);
		return new Common::MemoryReadStream(_playbackFile->getHeader().saveFiles[fileName].buffer, _playbackFile->getHeader().saveFiles[fileName].size);
	case kRecorderRecord:
		saveFile = _realSaveManager->openForLoading(fileName);
		if (saveFile != nullptr) {
			_recordFile->addSaveFile(fileName, saveFile);
			saveFile->seek(0);
		}
		return saveFile;
	default:
		return nullptr;
	}
}

Common::SaveFileManager *EventRecorder::getSaveManager(Common::SaveFileManager *realSaveManager) {
	_realSaveManager = realSaveManager;
	if (_recordMode != kPassthrough) {
		return &_fakeSaveManager;
	} else {
		return realSaveManager;
	}
}

void EventRecorder::preDrawOverlayGui() {
	if (!_controlPanel)
		return;

	// GUI dialogs own the overlay while recording is suspended.
	if (_acquireCount > 0)
		return;

	if ((_initialized) || (_needRedraw)) {
		RecordMode oldMode = _recordMode;
		_recordMode = kPassthrough;
		if (g_engine)
			g_engine->suspendHotspots();
		g_system->showOverlay();
		// Opaque overlays contain a copy of the game screen. Refresh that
		// copy on every presented frame, even when the panel hasn't changed.
		if (g_gui.checkScreenChange() || _redrawControlPanel || !g_system->hasFeature(OSystem::kFeatureOverlaySupportsAlpha)) {
			_redrawControlPanel = false;
			g_gui.theme()->clearAll();
			g_gui.theme()->drawToBackbuffer();
			_controlPanel->drawDialog(kDrawLayerBackground);
			g_gui.theme()->drawToScreen();
			g_gui.theme()->copyBackBufferToScreen();
			_controlPanel->drawDialog(kDrawLayerForeground);
			g_gui.theme()->updateScreen();
		}
		_recordMode = oldMode;
	}
}

void EventRecorder::postDrawOverlayGui() {
	if (_initialized && _fastPlayback && _recordMode == kRecorderPlayback && !_acquireCount)
		_lastPresentTime = SDL_GetTicks();

	if (!_controlPanel)
		return;

	if (_acquireCount > 0)
		return;

	if ((_initialized) || (_needRedraw)) {
		RecordMode oldMode = _recordMode;
		_recordMode = kPassthrough;
	    g_system->hideOverlay();
		_recordMode = oldMode;
	}
}

Common::StringArray EventRecorder::listSaveFiles(const Common::String &pattern) {
	if ((_recordMode == kRecorderPlayback) || (_recordMode == kRecorderUpdate)) {
		Common::StringArray result;
		for (Common::HashMap<Common::String, Common::PlaybackFile::SaveFileBuffer>::iterator  i = _playbackFile->getHeader().saveFiles.begin(); i != _playbackFile->getHeader().saveFiles.end(); ++i) {
			if (i->_key.matchString(pattern, false, "/")) {
				result.push_back(i->_key);
			}
		}
		return result;
	} else {
		return _realSaveManager->listSavefiles(pattern);
	}
}

void EventRecorder::setFileHeader() {
	if ((_recordMode != kRecorderRecord) && (_recordMode != kRecorderUpdate)) {
		return;
	}
	TimeDate t;
	QualifiedGameDescriptor desc = EngineMan.findTarget(ConfMan.getActiveDomainName());
	g_system->getTimeAndDate(t);
	if (_author.empty()) {
		setAuthor("Unknown Author");
	}
	if (_name.empty()) {
		g_eventRec.setName(Common::String::format("%.2d.%.2d.%.4d ", t.tm_mday, t.tm_mon + 1, 1900 + t.tm_year) + desc.description);
	}
	_recordFile->getHeader().author = _author;
	_recordFile->getHeader().notes = _desc;
	_recordFile->getHeader().name = _name;
}

SDL_Surface *EventRecorder::getSurface(int width, int height) {
	// Create a RGB565 surface of the requested dimensions.
#if SDL_VERSION_ATLEAST(3, 0, 0)
	return SDL_CreateSurface(width, height, SDL_PIXELFORMAT_RGB565);
#else
	return SDL_CreateRGBSurface(SDL_SWSURFACE, width, height, 16, 0xF800, 0x07E0, 0x001F, 0x0000);
#endif
}

bool EventRecorder::switchMode() {
	const Plugin *plugin = PluginMan.findEnginePlugin(ConfMan.get("engineid"));
	bool metaInfoSupport = plugin->get<MetaEngine>().hasFeature(MetaEngine::kSavesSupportMetaInfo);
	bool featuresSupport = metaInfoSupport &&
						  g_engine->canSaveGameStateCurrently() &&
						  plugin->get<MetaEngine>().hasFeature(MetaEngine::kSupportsListSaves) &&
						  plugin->get<MetaEngine>().hasFeature(MetaEngine::kSupportsDeleteSave);
	if (!featuresSupport) {
		return false;
	}

	const Common::String target = ConfMan.getActiveDomainName();
	SaveStateList saveList = plugin->get<MetaEngine>().listSaves(target.c_str());

	int emptySlot = 1;
	for (const auto &x : saveList) {
		int saveSlot = x.getSaveSlot();
		if (saveSlot == 0) {
			continue;
		}
		if (emptySlot != saveSlot) {
			break;
		}
		emptySlot++;
	}
	Common::String saveName;
	if (emptySlot >= 0) {
		saveName = Common::String::format("Save %d", emptySlot + 1);
		Common::Error status = g_engine->saveGameState(emptySlot, saveName);
		if (status.getCode() == Common::kNoError) {
			Common::Event eventReturnToLauncher;
			eventReturnToLauncher.type = Common::EVENT_RETURN_TO_LAUNCHER;
			g_system->getEventManager()->pushEvent(eventReturnToLauncher);
		}
	}
	ConfMan.set("record_mode", "", Common::ConfigManager::kTransientDomain);
	ConfMan.setInt("save_slot", emptySlot, Common::ConfigManager::kTransientDomain);
	_needcontinueGame = true;
	return true;
}

bool EventRecorder::checkForContinueGame() {
	bool result = _needcontinueGame;
	_needcontinueGame = false;
	return result;
}

void EventRecorder::deleteTemporarySave() {
	if (_temporarySlot == -1) return;
	const Plugin *plugin = PluginMan.findEnginePlugin(ConfMan.get("engineid"));
	const Common::String target = ConfMan.getActiveDomainName();
	 plugin->get<MetaEngine>().removeSaveState(target.c_str(), _temporarySlot);
	_temporarySlot = -1;
}

bool EventRecorder::isImGuiRecorderEnabled() const {
#ifdef USE_IMGUI
	return debugChannelSet(-1, kDebugImGui);
#else
	return false;
#endif
}

bool EventRecorder::shouldShowControlPanel() const {
	if (isImGuiRecorderEnabled())
		return false;
	if (ConfMan.getBool("disable_display"))
		return false;
	return true;
}

#ifdef USE_IMGUI

void EventRecorder::showImGui() {
	if (_recordMode == kPassthrough || !_initialized)
		return;

	if (!isImGuiRecorderEnabled())
		return;

	// --- Design ---
	const float windowWidth = 190.0f;
	const ImVec2 btnSize(34, 24);
	const ImVec4 colorRed(0.95f, 0.25f, 0.25f, 1.0f);
	const ImVec4 colorBlue(0.25f, 0.75f, 0.95f, 1.0f);
	const ImVec4 colorAmber(0.95f, 0.75f, 0.10f, 1.0f);

	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10, 8));
	ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,   ImVec2(6, 6));
	ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 6.0f);
	ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.12f, 0.12f, 0.15f, 0.96f));

	ImGui::SetNextWindowSize(ImVec2(windowWidth, 0));
	ImGui::SetNextWindowPos(ImVec2(15, 15), ImGuiCond_FirstUseEver);
	
	if (ImGui::Begin("Recorder", nullptr,
		ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_AlwaysAutoResize | 
		ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoTitleBar)) {

		bool isRecording = (_recordMode == kRecorderRecord);
		bool isPaused    = (_recordMode == kRecorderPlaybackPause);
		bool isPlayback  = (_recordMode == kRecorderPlayback || _recordMode == kRecorderUpdate);

		// --- Status & Timer ---
		ImVec4 modeColor = isRecording ? colorRed : (isPaused ? colorAmber : colorBlue);
		const char *modeIcon = isRecording ? ICON_MS_FIBER_MANUAL_RECORD : (isPaused ? ICON_MS_PAUSE_CIRCLE : ICON_MS_PLAY_CIRCLE);
		
		ImGui::TextColored(modeColor, "%s", modeIcon);
		ImGui::SameLine();
		ImGui::Text("%s", isRecording ? "REC" : (isPaused ? "PAUSE" : "PLAY"));
		
		uint32 secs = _fakeTimer / 1000;
		ImGui::SameLine(ImGui::GetContentRegionAvail().x - ImGui::CalcTextSize("00:00:00").x + 8);
		ImGui::TextDisabled("%02u:%02u:%02u", secs / 3600, (secs % 3600) / 60, secs % 60);

		// --- Controls ---
		float totalButtonsWidth = (btnSize.x * 3) + (ImGui::GetStyle().ItemSpacing.x * 2);
		ImGui::SetCursorPosX((windowWidth - totalButtonsWidth) * 0.5f);

		if (ImGui::Button(ICON_MS_STOP, btnSize)) {
			deinit();
		}
		ImGui::SetItemTooltip("Stop");
		ImGui::SameLine();

		const char *pauseIcon = isPaused ? ICON_MS_PLAY_ARROW : ICON_MS_PAUSE;
		if (isPaused) {
			ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(colorAmber.x, colorAmber.y, colorAmber.z, 0.4f));
		}
		if (ImGui::Button(pauseIcon, btnSize)) {
			togglePause();
		}
		if (isPaused) {
			ImGui::PopStyleColor();
		}
		ImGui::SetItemTooltip(isPaused ? "Resume" : "Pause");
		ImGui::SameLine();

		bool canFF = (isPlayback || isPaused);
		if (!canFF) {
			ImGui::BeginDisabled();
		}
		const char *ffIcon = _fastPlayback ? ICON_MS_FAST_REWIND : ICON_MS_FAST_FORWARD;
		if (_fastPlayback) {
			ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(colorBlue.x, colorBlue.y, colorBlue.z, 0.4f));
		}
		if (ImGui::Button(ffIcon, btnSize)) {
			setFastPlayback(!_fastPlayback);
		}
		if (_fastPlayback) {
			ImGui::PopStyleColor();
		}
		ImGui::SetItemTooltip(_fastPlayback ? "Normal" : "Fast");
		if (!canFF) {
			ImGui::EndDisabled();
		}
	}
	ImGui::End();

	ImGui::PopStyleColor();
	ImGui::PopStyleVar(3);
}
#endif // USE_IMGUI

} // End of namespace GUI

#endif // ENABLE_EVENTRECORDER

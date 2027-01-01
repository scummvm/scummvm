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

/*************************************
 *
 * USED IN:
 * The Apartment 2.0
 * Cellofania
 *
 *************************************/

/*
 * --AppleAudioCD, CDAudio, 1.0, 4/3/90
 * --
 * --© 1989, 1990 MacroMind, Inc.
 * -- by Jeff Tanner
 * --
 * ------------------------------------------------------
 * ------------------------------------------------------
 * --  An Apple CD SC Player must be mounted
 * --      in order for this XObject to operate properly.
 * --      The easiest way to check for mounting is to
 * --      check the desktop for the CD icon.
 * ------------------------------------------------------
 * ------------------------------------------------------
 * -- This XObject recognizes only the first player in the SCSI chain .
 * ------------------------------------------------------
 * ------------------------------------------------------
 * --=METHODS=--
 * X   mNew --Creates a new instance of the XObject.
 * X   mDispose --Disposes of the instance.
 * S   mName --Returns name of the XObject.
 * ------------------------------------------------------
 * ------------------------------------------------------
 * -- PLAY CD METHODS:
 * S   mPlay --Plays current track from the beginning.
 * SI mPlayTrack, trackNum --Plays the specified track from the beginning.
 * SS   mPlayName, trackName --Plays by track name.
 * --      Note: The full pathname is unnecessary.
 * --      The track names for tracks 1 - 9 are
 * --          "TRACK<space><space>trackNum" and for tracks 10 to 99 are
 * --          "TRACK<space>trackNum".
 * SIII mPlayAbsTime, minute, second, frame --Starts play at absolute time position on current CD-ROM.
 * --
 * SIIIIII mPlaySegment, startMin, startSec, startFrm, stopMin, stopSec, stopFrm
 * --          < startMin, startSec, startFrm > - Start time
 * --          < stopMin, stopSec, stopFrm > - Stop time
 * SII  mAskPlay, leftDialog, topDialog        --With a file dialog box,
 * --                                  selects an Audio track to play.
 * --          < leftDialog, topDialog > - Where to place the file dialog box
 * ------------------------------------------------------
 * S   mStepFwd --Steps forward one track and Plays.
 * S   mStepBwd --Steps back one track and Plays.
 * --
 * S    mPause --Pauses the player.
 * --      When this method is called a second time,
 * --      the player will continue in normal play mode.
 * S    mContinue --Continues the mode prior to calling mPause.
 * --
 * S    mStop                              --Stops play.
 * SI   mStopTrack, trackNum               --Stops when the selected track finishes playing.
 * SIII mStopAbsTime, minute, second, frame --Stops play at a specified absolute time position.
 * S    mRemoveStop -- Removes stop conditions.
 * --          Stop conditions are set with these methods:
 * --                  mPlaySegment
 * --                  mStopTrack
 * --                  mStopAbsTime
 * --
 * S    mEject --Ejects CD-ROM from drive.
 * --
 * ------------------------------------------------------
 * ------------------------------------------------------
 * -- STATUS METHODS:
 * S    mStatus --Returns status of Audio CD player.
 * --      Returns message strings:
 * --          Audio play in progress
 * --          Audio pause in operation
 * --          Audio muting on
 * --          Audio play operation completed
 * --          Error occurred during audio play
 * --          Not currently playing
 * --
 * S    mPlayMode      --Returns a play mode from audio track.
 * --      The play mode describes how to play the audio track.
 * --      Returns message strings:
 * --          Muting on (no audio)
 * --          Right channel through right channel only
 * --          Left channel through right channel only
 * --          Left and right channels through right channel only
 * --          Right channel through left channel only
 * --          Right channel through left and right channel
 * --          Right channel through left channel,
 * --              Left channel through right channel
 * --          Right channel through left channel,
 * --              Left and right channels through right channel
 * --          Left channel through left channel only
 * --          Left channel through left channel,
 * --              Right channel through right channel (Stereo)
 * --          Left channel through left and right channel
 * --          Left channel through left channel,
 * --              Left and right channels through right channel
 * --          Left and right channels through left channel only
 * --          Left and right channels through left channel,
 * --              Right channel through right channel
 * --          Left and right channels through left channel,
 * --              Left channel through right channel
 * --          Left and right channels through
 * --              both left channel and right channel (Mono)
 * --
 * S    mCurrentFormat         --Returns the format of the current track.
 * --      Returns message strings:
 * --          2 audio channels without preemphasis
 * --          2 audio channels with preemphasis
 * --          4 audio channels without preemphasis
 * --          4 audio channels with preemphasis
 * --          Data track
 * --
 * ------------------------------------------------------
 * ------------------------------------------------------
 * --
 * I    mCurrentTrack --Returns number of the current track.
 * S    mCurrentTime  --Returns the current absolute time (min:sec:frm).
 * --
 * I    mFirstTrack  -- Returns first track number on current CD-ROM.
 * I    mLastTrack  -- Returns last track number on current CD-ROM.
 * S    mTotalTime -- Returns total time on current CD-ROM (min:sec:frm)
 * ------------------------------------------------------
 * ------------------------------------------------------
 * -- SCANNING METHODS:
 * -- Starting at a specific time:
 * --   min, sec, and frm parameters are to indicate
 * --      the absolute time to start scan.
 * --   monitorP - if true, it will stop scan moment mouse
 * --      is released, and continue playing at current position.
 * --      However, this will inhibit all other events.
 * --      Otherwise use mStopScan method.
 * SIIII mScanFwd min, sec, frm, monitorP -- Fast forward scan
 * SIIII mScanBwd min, sec, frm, monitorP -- Fast reverse scan
 * --
 * S   mStopScan --Stops scan and continues playing at current position.
 * --
 * --  End description of AppleAudioCD XObject methods.
 * ------------------------------------------------------
 * ------------------------------------------------------
 */

#include "audio/audiostream.h"
#include "backends/audiocd/audiocd.h"
#include "common/file.h"
#include "common/formats/cue.h"
#include "director/director.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/xlibs/c/cdromxobj.h"

namespace Director {

const char *const CDROMXObj::xlibName = "AppleAudioCD";
const XlibFileDesc CDROMXObj::fileNames[] = {
	{ "CD-ROM XObj",	nullptr },
	{ "AppleAudioCD",	nullptr },
	{ nullptr,			nullptr },
};

static const MethodProto xlibMethods[] = {
	{ "new",			CDROMXObj::m_new,			 0, 0,	200 },	// D2
	{ "Name",			CDROMXObj::m_name,		 	 0, 0,	200 },	// D2
	{ "Play",			CDROMXObj::m_play,		 	 0, 0,	200 },	// D2
	{ "PlayTrack",		CDROMXObj::m_playTrack,	 	 1, 1,	200 },	// D2
	{ "PlayName",		CDROMXObj::m_playName,	 	 1, 1,  200 },	// D2
	{ "PlayAbsTime",	CDROMXObj::m_playAbsTime,	 3, 3,  200 },	// D2
	{ "PlaySegment",	CDROMXObj::m_playSegment,	 6, 6,  200 },	// D2
	{ "AskPlay",		CDROMXObj::m_askPlay,		 2, 2,  200 },	// D2
	{ "StepFwd",		CDROMXObj::m_stepFwd,		 0, 0,  200 },	// D2
	{ "StepBwd",		CDROMXObj::m_stepBwd,		 0, 0,  200 },	// D2
	{ "Pause",			CDROMXObj::m_pause,			 0, 0,  200 },	// D2
	{ "Continue",		CDROMXObj::m_continue,		 0, 0,  200 },	// D2
	{ "Stop",			CDROMXObj::m_stop,			 0, 0,  200 },	// D2
	{ "StopTrack",		CDROMXObj::m_stopTrack,		 1, 1,  200 },	// D2
	{ "StopAbsTime",	CDROMXObj::m_stopAbsTime,	 3, 3,  200 },	// D2
	{ "RemoveStop",		CDROMXObj::m_removeStop,	 0, 0,  200 },	// D2
	{ "Eject",			CDROMXObj::m_eject,			 0, 0,  200 },	// D2
	{ "Status",			CDROMXObj::m_status,		 0, 0,  200 },	// D2
	{ "PlayMode",		CDROMXObj::m_playMode,		 0, 0,  200 },	// D2
	{ "CurrentFormat",	CDROMXObj::m_currentFormat,  0, 0,  200 },	// D2
	{ "CurrentTrack",	CDROMXObj::m_currentTrack,	 0, 0,  200 },	// D2
	{ "CurrentTime",	CDROMXObj::m_currentTime,	 0, 0,  200 },	// D2
	{ "FirstTrack",		CDROMXObj::m_firstTrack,	 0, 0,  200 },	// D2
	{ "LastTrack",		CDROMXObj::m_lastTrack,		 0, 0,  200 },	// D2
	{ "TotalTime",		CDROMXObj::m_totalTime,		 0, 0,  200 },	// D2
	{ "ScanFwd",		CDROMXObj::m_scanFwd,		 4, 4,  200 },	// D2
	{ "ScanBwd",		CDROMXObj::m_scanBwd,		 4, 4,  200 },	// D2
	{ "StopScan",		CDROMXObj::m_stopScan,		 0, 0,  200 },	// D2
	{ nullptr, nullptr, 0, 0, 0 }
};

void CDROMXObj::open(ObjectType type, const Common::Path &path) {
	if (type == kXObj) {
		CDROMXObject::initMethods(xlibMethods);
		CDROMXObject *xobj = new CDROMXObject(kXObj);
		g_lingo->exposeXObject(xlibName, xobj);
	}
}

void CDROMXObj::close(ObjectType type) {
	if (type == kXObj) {
		CDROMXObject::cleanupMethods();
		g_lingo->_globalvars[xlibName] = Datum();
	}
}

enum {
	kFramesPerSecond = 75,
	kLeadIn = 2 * kFramesPerSecond,
	kScanSpeed = 10,	// shortcut: guessed, only the drive knows it, measure when a real one is at hand
	kMaxTracks = 99
};

AudioDisc::AudioDisc() {
	AudioCDManager *cd = g_system->getAudioCDManager();
	cd->open();

	// Only a cue sheet knows how long a data track is
	Common::File cueFile;
	Common::ScopedPtr<Common::CueSheet> cue;
	if (cueFile.open("disc.cue"))
		cue.reset(new Common::CueSheet(cueFile.readString(0, cueFile.size()).c_str()));

	_end = kLeadIn;
	for (int i = 1; i <= kMaxTracks; i++) {
		const bool isAudio = cd->existExtractedCDAudioFiles(i);
		Common::CueSheet::CueTrack *cueTrack = cue ? cue->getTrack(i) : nullptr;
		if (!isAudio && !cueTrack && i > 1)
			break;

		Track track;
		track.start = _end;
		if (cueTrack && !cueTrack->indices.empty()) {
			const int index = cueTrack->indices.size() > 1 && cueTrack->indices[1] >= 0 ? cueTrack->indices[1] : cueTrack->indices[0];
			track.start = kLeadIn + MAX(0, index);
		}

		track.isData = !isAudio;
		_end = track.start;

		if (isAudio) {
			const Common::String names[] = { Common::String::format("track%d", i), Common::String::format("track%02d", i), Common::String::format("track_%d", i), Common::String::format("track_%02d", i) };
			Common::ScopedPtr<Audio::SeekableAudioStream> stream;
			for (uint k = 0; k < ARRAYSIZE(names) && !stream; k++)
				stream.reset(Audio::SeekableAudioStream::openStreamFile(Common::Path(names[k])));
			if (stream)
				_end += stream->getLength().convertToFramerate(kFramesPerSecond).totalNumberOfFrames();
		}

		_tracks.push_back(track);
	}

	if (_tracks.size() == 1 && _tracks[0].isData)
		_tracks.clear();

	_stop = _end;
	_position = kLeadIn;
	g_system->getEventManager()->getEventDispatcher()->registerObserver(this, 1, false, true);
}

AudioDisc::~AudioDisc() {
	g_system->getEventManager()->getEventDispatcher()->unregisterObserver(this);
	g_system->getAudioCDManager()->stop();
	g_system->getAudioCDManager()->close();
}

int AudioDisc::trackAt(int frame) const {
	int track = numTracks();
	while (track > 1 && frame < _tracks[track - 1].start)
		track--;
	return track;
}

// Plays from the position to the end of its track, update() goes on with the next one
void AudioDisc::start() {
	_playingTrack = trackAt(_position);
	_startPosition = _position;
	_startTime = g_system->getMillis();
	_scanSpeed = 0;
	_state = kPlaying;
	if (isData(_playingTrack))
		return;		// Silent

	const int offset = _position - _tracks[_playingTrack - 1].start;
	g_system->getAudioCDManager()->play(_playingTrack, 1, offset, trackEnd(_playingTrack) - _position);
}

void AudioDisc::update() {
	if (_state != kPlaying)
		return;

	const int frames = (int)((uint64)(g_system->getMillis() - _startTime) * kFramesPerSecond / 1000);
	_position = MAX(_startPosition + frames * (_scanSpeed ? _scanSpeed : 1), (int)kLeadIn);

	if (_position >= _stop) {
		_position = _stop;
		_state = kCompleted;
		g_system->getAudioCDManager()->stop();
	} else if (!_scanSpeed && trackAt(_position) != _playingTrack) {
		start();
	}
}

void AudioDisc::play(int frame) {
	_position = CLIP(frame, (int)kLeadIn, _end);
	if (_position >= _stop)
		_stop = _end;
	start();
}

void AudioDisc::playTrack(int track) {
	int first = 1;
	while (first < numTracks() && _tracks[first - 1].isData)
		first++;
	_stop = _end;
	play(_tracks[CLIP(track, first, numTracks()) - 1].start);
}

// shortcut: silent, a drive plays short pieces while it scans
void AudioDisc::scan(int frame, bool isBackward) {
	play(frame);
	g_system->getAudioCDManager()->stop();
	_scanSpeed = isBackward ? -kScanSpeed : kScanSpeed;
}

void AudioDisc::pause() {
	update();
	if (_state == kPlaying) {
		g_system->getAudioCDManager()->stop();
		_state = kPaused;
	}
}

void AudioDisc::resume() {
	if (_state == kPaused)
		start();
}

// The drive is sent to the third second and stops there
void AudioDisc::stop() {
	g_system->getAudioCDManager()->stop();
	_position = kLeadIn + kFramesPerSecond;
	_stop = _end;
	_state = kCompleted;
}

void AudioDisc::eject() {
	g_system->getAudioCDManager()->stop();
	_tracks.clear();
	_state = kIdle;
}

CDROMXObject::CDROMXObject(ObjectType ObjectType) :Object<CDROMXObject>("AppleAudioCD") {
	_objType = ObjectType;
	_disc = Common::SharedPtr<AudioDisc>(new AudioDisc());
}

static AudioDisc *getDisc() {
	AudioDisc *disc = static_cast<CDROMXObject *>(g_lingo->_state->me.u.obj)->_disc.get();
	disc->update();
	return disc;
}

// Most methods return "OK" or an error
static void pushResult(const char *error = nullptr) {
	g_lingo->push(Datum(Common::String(error ? error : "OK")));
}

// For methods which need a disc
static bool checkDisc(AudioDisc *disc) {
	if (!disc->isPresent())
		pushResult("Specified volume does not exist");
	return disc->isPresent();
}

// Without a disc it is the time returned last, by any method
static void pushTime(AudioDisc *disc, int frame) {
	const int seconds = frame / kFramesPerSecond;
	if (disc->isPresent()) {
		if (seconds >= 60 * 60)		// The original does not show more
			disc->_lastTime = "00:00:00";
		else
			disc->_lastTime = Common::String::format("%02d:%02d:%02d", seconds / 60, seconds % 60, frame % kFramesPerSecond);
	}

	g_lingo->push(Datum(disc->_lastTime));
}

struct DiscTime {
	int minute, second, frame;

	void pop() {
		frame = g_lingo->pop().asInt();
		second = g_lingo->pop().asInt();
		minute = g_lingo->pop().asInt();
	}
	int toFrames() const { return (minute * 60 + second) * kFramesPerSecond + frame; }
	bool isTooEarly() const { return minute == 0 && second <= 2; }
	const char *getError() const {
		if (minute < 0 || minute > 99)
			return "Minutes is out of range: 0 to 99";
		if (second < 0 || second > 59)
			return "Seconds is out of range: 0 to 59";
		if (frame < 0 || frame >= kFramesPerSecond)
			return "Frames is out of range: 0 to 74";
		return isTooEarly() ? "Setting cannot be less than 2 seconds" : nullptr;
	}
};

void CDROMXObj::m_new(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(g_lingo->_state->me);
}

// Returns the name of the XObj
void CDROMXObj::m_name(int nargs) {
	g_lingo->push(Datum("Apple Audio CD"));
}

// The current track from its start
void CDROMXObj::m_play(int nargs) {
	AudioDisc *disc = getDisc();
	if (!checkDisc(disc))
		return;
	disc->playTrack(disc->trackAt(disc->_position));
	pushResult();
}

void CDROMXObj::m_playTrack(int nargs) {
	AudioDisc *disc = getDisc();
	const int track = g_lingo->pop().asInt();
	if (!checkDisc(disc))
		return;
	disc->playTrack(track);
	pushResult();
}

// Name format is "TRACK NN", with one-digit tracks padded with a leading space
void CDROMXObj::m_playName(int nargs) {
	AudioDisc *disc = getDisc();
	const Common::String name = g_lingo->pop().asString();
	if (!checkDisc(disc))
		return;

	const int track = name.size() > 6 && name.hasPrefixIgnoreCase("TRACK ") ? atoi(name.c_str() + 6) : 0;
	if (track < 1 || track > disc->numTracks()) {
		pushResult("File not found");
		return;
	}

	disc->playTrack(track);
	pushResult();
}

void CDROMXObj::m_playAbsTime(int nargs) {
	AudioDisc *disc = getDisc();
	DiscTime time;
	time.pop();
	if (!checkDisc(disc))
		return;
	if (!time.getError())
		disc->play(time.toFrames());
	pushResult(time.getError());
}

void CDROMXObj::m_playSegment(int nargs) {
	AudioDisc *disc = getDisc();
	DiscTime from, to;
	to.pop();
	from.pop();
	if (!checkDisc(disc))
		return;

	const char *error = nullptr;
	if (from.minute < 0 || from.minute > 99)
		error = "Start minute is out of range: 0 to 99";
	else if (to.minute < 0 || to.minute > 99)
		error = "Stop minute is out of range: 0 to 99";
	else if (from.second < 0 || from.second > 59)
		error = "Start second is out of range: 0 to 59";
	else if (to.second < 0 || to.second > 59)
		error = "Stop second is out of range: 0 to 59";
	else if (from.frame < 0 || from.frame >= kFramesPerSecond)
		error = "Start frame is out of range: 0 to 74";
	else if (to.frame < 0 || to.frame >= kFramesPerSecond)
		error = "Stop frame is out of range: 0 to 74";
	else if (from.isTooEarly())
		error = "Setting cannot be less than 2 seconds";
	if (!error) {
		disc->play(from.toFrames());
		disc->_stop = MIN(to.toFrames(), disc->_end);
	}

	pushResult(error);
}

XOBJSTUB(CDROMXObj::m_askPlay, "")

// After the last track comes the first one
void CDROMXObj::m_stepFwd(int nargs) {
	AudioDisc *disc = getDisc();
	if (!checkDisc(disc))
		return;
	const int track = disc->trackAt(disc->_position);
	disc->playTrack(track < disc->numTracks() ? track + 1 : 1);
	pushResult();
}

void CDROMXObj::m_stepBwd(int nargs) {
	AudioDisc *disc = getDisc();
	if (!checkDisc(disc))
		return;
	const int track = disc->trackAt(disc->_position);
	disc->playTrack(track > 1 ? track - 1 : disc->numTracks());
	pushResult();
}

// The second time it plays on
void CDROMXObj::m_pause(int nargs) {
	AudioDisc *disc = getDisc();
	if (!checkDisc(disc))
		return;

	if (disc->_state == AudioDisc::kPaused)
		disc->resume();
	else
		disc->pause();

	pushResult();
}

void CDROMXObj::m_continue(int nargs) {
	AudioDisc *disc = getDisc();
	if (!checkDisc(disc))
		return;
	disc->resume();
	pushResult();
}

void CDROMXObj::m_stop(int nargs) {
	AudioDisc *disc = getDisc();
	if (!checkDisc(disc))
		return;
	disc->stop();
	pushResult();
}

// Stops at the end of the track
void CDROMXObj::m_stopTrack(int nargs) {
	AudioDisc *disc = getDisc();
	const int track = g_lingo->pop().asInt();
	if (!checkDisc(disc))
		return;
	disc->_stop = disc->trackEnd(CLIP(track, 1, disc->numTracks()));
	pushResult();
}

void CDROMXObj::m_stopAbsTime(int nargs) {
	AudioDisc *disc = getDisc();
	DiscTime time;
	time.pop();
	if (!checkDisc(disc))
		return;
	if (!time.getError())
		disc->_stop = MIN(time.toFrames(), disc->_end);
	pushResult(time.getError());
}

void CDROMXObj::m_removeStop(int nargs) {
	AudioDisc *disc = getDisc();
	if (!checkDisc(disc))
		return;
	disc->_stop = disc->_end;
	pushResult();
}

void CDROMXObj::m_eject(int nargs) {
	AudioDisc *disc = getDisc();
	if (!checkDisc(disc))
		return;
	disc->eject();
	pushResult();
}

void CDROMXObj::m_status(int nargs) {
	AudioDisc *disc = getDisc();
	const char *status = "Not currently playing";
	if (!disc->isPresent())
		// shortcut: a real disc without extracted tracks counts as none, ask the drive if a title needs it
		status = "No Audio CD Status";
	else if (disc->_state == AudioDisc::kPlaying)
		status = "Audio play in progress";
	else if (disc->_state == AudioDisc::kPaused)
		status = "Audio pause in operation";
	else if (disc->_state == AudioDisc::kCompleted)
		status = "Audio play operation completed";

	g_lingo->push(Datum(status));
}

// The channels are never changed
void CDROMXObj::m_playMode(int nargs) {
	g_lingo->push(Datum(getDisc()->isPresent() ? "Left channel through left channel, Right channel through right channel (Stereo)" : "No Play Mode Information"));
}

void CDROMXObj::m_currentFormat(int nargs) {
	AudioDisc *disc = getDisc();
	if (!disc->isPresent())
		g_lingo->push(Datum("No Current Format Information"));
	else
		g_lingo->push(Datum(disc->isData(disc->trackAt(disc->_position)) ? "Data track" : "2 audio channels without preemphasis"));
}

void CDROMXObj::m_currentTrack(int nargs) {
	AudioDisc *disc = getDisc();
	g_lingo->push(Datum(disc->isPresent() ? disc->trackAt(disc->_position) : 0));
}

void CDROMXObj::m_currentTime(int nargs) {
	AudioDisc *disc = getDisc();
	pushTime(disc, disc->_position);
}

void CDROMXObj::m_firstTrack(int nargs) {
	g_lingo->push(Datum(getDisc()->isPresent() ? 1 : 0));
}

void CDROMXObj::m_lastTrack(int nargs) {
	g_lingo->push(Datum(getDisc()->numTracks()));
}

void CDROMXObj::m_totalTime(int nargs) {
	AudioDisc *disc = getDisc();
	pushTime(disc, disc->_end);
}

static void scan(bool isBackward) {
	AudioDisc *disc = getDisc();
	const bool untilRelease = g_lingo->pop().asInt();
	DiscTime time;
	time.pop();
	if (!checkDisc(disc))
		return;

	disc->scan(time.toFrames(), isBackward);

	if (untilRelease) {
		while (g_system->getEventManager()->getButtonState() && !g_director->shouldQuit()) {
			g_director->processSysEvents();
			g_director->draw();
			g_director->delayMillis(10);
		}

		disc->update();
		disc->play(disc->_position);
	}

	pushResult();
}

void CDROMXObj::m_scanFwd(int nargs) {
	scan(false);
}

void CDROMXObj::m_scanBwd(int nargs) {
	scan(true);
}

void CDROMXObj::m_stopScan(int nargs) {
	AudioDisc *disc = getDisc();
	if (!checkDisc(disc))
		return;
	disc->play(disc->_position);
	pushResult();
}

} // End of namespace Director

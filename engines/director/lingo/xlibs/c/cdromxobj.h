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

#ifndef DIRECTOR_LINGO_XLIBS_CDROMXOBJ_H
#define DIRECTOR_LINGO_XLIBS_CDROMXOBJ_H

#include "common/events.h"
#include "common/ptr.h"

namespace Director {

// An audio disc in a drive which plays on from track to track. Its tracks are files such as track01.mp3.
// Times are in frames, 75 a second, and include the two seconds before the first track.
class AudioDisc : public Common::EventObserver {
public:
	enum State {	// The values of the drive
		kPlaying = 0,
		kPaused = 1,
		kCompleted = 3,
		kIdle = 5
	};

	struct Track {
		int start = 0;
		bool isData = false;
	};

	AudioDisc();
	~AudioDisc() override;

	bool notifyEvent(const Common::Event &event) override { return false; }
	void notifyPoll() override { update(); }

	void update();
	void play(int frame);
	void playTrack(int track);
	void scan(int frame, bool isBackward);
	void pause();
	void resume();
	void stop();
	void eject();

	bool isPresent() const { return !_tracks.empty(); }
	int numTracks() const { return _tracks.size(); }
	int trackAt(int frame) const;
	int trackEnd(int track) const { return track < numTracks() ? _tracks[track].start : _end; }
	bool isData(int track) const { return isPresent() && _tracks[track - 1].isData; }

	State _state = kIdle;
	int _position = 0;
	int _end = 0;
	int _stop = 0;		// Where the play stops, normally the end of the disc
	Common::String _lastTime;

private:
	void start();

	Common::Array<Track> _tracks;	// The first one has the number 1
	int _playingTrack = 0;
	int _scanSpeed = 0;	// 0 while it plays normally
	int _startPosition = 0;
	uint32 _startTime = 0;
};

class CDROMXObject : public Object<CDROMXObject> {
public:
	CDROMXObject(ObjectType objType);

	Common::SharedPtr<AudioDisc> _disc;	// Shared by all objects, it plays on without them
};

namespace CDROMXObj {

extern const char *const xlibName;
extern const XlibFileDesc fileNames[];

void open(ObjectType type, const Common::Path &path);
void close(ObjectType type);

void m_new(int nargs);
void m_name(int nargs);
void m_play(int nargs);
void m_playTrack(int nargs);
void m_playName(int nargs);
void m_playAbsTime(int nargs);
void m_playSegment(int nargs);
void m_askPlay(int nargs);
void m_stepFwd(int nargs);
void m_stepBwd(int nargs);
void m_pause(int nargs);
void m_continue(int nargs);
void m_stop(int nargs);
void m_stopTrack(int nargs);
void m_stopAbsTime(int nargs);
void m_removeStop(int nargs);
void m_eject(int nargs);
void m_status(int nargs);
void m_playMode(int nargs);
void m_currentFormat(int nargs);
void m_currentTrack(int nargs);
void m_currentTime(int nargs);
void m_firstTrack(int nargs);
void m_lastTrack(int nargs);
void m_totalTime(int nargs);
void m_scanFwd(int nargs);
void m_scanBwd(int nargs);
void m_stopScan(int nargs);

} // End of namespace CDROMXObj

} // End of namespace Director

#endif

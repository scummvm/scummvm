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

#ifndef NGI_NEWBARMALEI_CDMUSIC_H
#define NGI_NEWBARMALEI_CDMUSIC_H

#include "common/scummsys.h"
#include "common/str.h"

namespace NGI {

namespace Newbarmalei {

/** The disc through MCI ("cddream") and its volume; the tracks are optional files, else silent */
class CdMusic {
public:
	/** dword_4E1B40: the sound is on */
	void init(bool enabled);
	/** App_createWindowAndInit (462E70): "play cddream notify", the disc from its first audio track */
	void start();
	/** App_ExitInstance (464550): "stop cddream" and "close cddream" */
	void shutdown();
	/** WndProc (461B20) MM_MCINOTIFY: the disc starts again; result is wParam (1 ended, 4 aborted) */
	void notify(int result);
	/** The mixer tells when a track is over, once a frame */
	void poll();
	/** cd_playTrack (477680): the track is queued for the fade of the volume */
	void queueTrack(int track);
	/** cd_playTrackNow (477710): the command is made, and sent when `now` */
	void playTrackNow(int track, bool now);
	/** audio_volumeTick (47C0B0): fades down, then the queued command goes (1) or it stops (0) */
	void volumeTick(int mode);
	/** audio_setVolumeFromDefault (47B7F0) */
	void resetVolume();
	/** audio_applyVolume (47C260) */
	void applyVolume();

	/** g_mciCommand */
	const Common::String &command() const { return _command; }
	/** dword_4E9730: a track is queued */
	bool active() const { return _active; }
	/** The volume of the line (g_auxVolumeWord2), 0 .. 65535 */
	uint16 volume() const { return _volume; }
	/** A track plays now */
	bool playing() const { return _playing; }
	/** dword_4E95B4: the track that cd_playTrack and cd_playTrackNow made the command for */
	int lastTrack() const { return _lastTrack; }
	/** dword_4E95BC: the track that was sent */
	int currentTrack() const { return _currentTrack; }

private:
	bool _enabled = false;
	Common::String _command;
	bool _active = false;
	/** dword_4E1D88: the first command goes out at once */
	bool _firstAtOnce = true;
	/** word_4E1D8C: the volume of the line at the start */
	uint16 _defaultVolume = 0xFFFF;
	uint16 _volume = 0xFFFF;
	/** dword_4E95B4 and dword_4E95BC */
	int _lastTrack = 0;
	int _currentTrack = 0;
	bool _playing = false;
	int _mciTrack = 0;
	int _endTrack = 0;

	void send(const Common::String &command);
	void startTrack(int track, int endTrack);
};

} // End of namespace Newbarmalei

} // End of namespace NGI

#endif

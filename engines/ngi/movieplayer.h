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

#ifndef NGI_MOVIEPLAYER_H
#define NGI_MOVIEPLAYER_H

#include "common/str.h"

namespace NGI {

/** CMoviePlayer (CSingleton): the state of a movie over the game; PP_Video is not ported */
class MoviePlayer {
public:
	/** CMoviePlayer::CMoviePlayer (12613C) */
	MoviePlayer();
	/** CMoviePlayer::~CMoviePlayer (126328) */
	~MoviePlayer();

	/** CMoviePlayer::PlayMovie (12627C): false while a movie plays or starts */
	bool playMovie(const Common::String &name, bool dontStretch);
	/** CMoviePlayer::Update (126382): true while the movie is on */
	bool update();
	/** CMoviePlayer::Stop (1262BC) */
	void stop();
	/** CMoviePlayer::Pause (1261BA) and Resume (1261CE) */
	void pause();
	void resume();
	/** CMoviePlayer::Render (1261B0) */
	void render();

	/** CMoviePlayer::OnKeyDown (126310), OnMouseLKeyUp (126318), OnMouseRKeyUp (126320) stop it */
	void onKeyDown(uint32 key);
	void onKeyUp(uint32 key);
	void onMouseLKeyDown(uint32 id, float x, float y);
	void onMouseRKeyDown(uint32 id, float x, float y);
	void onMouseLKeyUp(uint32 id, float x, float y);
	void onMouseRKeyUp(uint32 id, float x, float y);

	bool isPlaying() const { return _playing; }

private:
	/** CMoviePlayer::FreeInterfaces (1261E2) */
	void freeInterfaces();
	/** CMoviePlayer::InitPlaying (1261F0): false when the platform cannot start the file */
	bool initPlaying();
	/** CMoviePlayer::PollGraphEvents (1262F2) */
	void pollGraphEvents();

	bool _playing = false; // +6
	bool _starting = false; // +7: PlayMovie was called, InitPlaying has not run yet
	bool _dontStretch = false; // +8
	Common::String _path; // +12
	bool _mediaEnded = false; // the PP_video_GetMediaEvent answer of the platform join
};

} // End of namespace NGI

#endif // NGI_MOVIEPLAYER_H

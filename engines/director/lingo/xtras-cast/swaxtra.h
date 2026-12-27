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

#ifndef DIRECTOR_LINGO_XTRAS_CAST_SWAXTRA_H
#define DIRECTOR_LINGO_XTRAS_CAST_SWAXTRA_H

#include "director/sound.h"
#include "director/lingo/xtras-cast/assetxtra.h"

namespace Director {

namespace AssetXtra {

AssetXtraCastMember *createSWA(Cast *cast, uint16 castId, XtraCastMember &source, const AssetInfo *asset);

void m_swaForcePreloadCuepoints(int nargs);
void m_swaGetError(int nargs);
void m_swaGetErrorString(int nargs);
void m_swaIdle(int nargs);
void m_swaIsPastCuePoint(int nargs);
void m_swaPause(int nargs);
void m_swaPlay(int nargs);
void m_swaPreLoadBuffer(int nargs);
void m_swaStop(int nargs);

} // End of namespace AssetXtra

// A sound file which is played while it is read. Each step is made at idle.
class SWACastMember : public AssetXtraCastMember, public IdleSound {
public:
	SWACastMember(Cast *cast, uint16 castId, XtraCastMember &source, const AssetXtra::AssetInfo *asset);
	SWACastMember(Cast *cast, uint16 castId, SWACastMember &source);
	~SWACastMember() override;

	CastMember *duplicate(Cast *cast, uint16 castId) override { return (CastMember *)(new SWACastMember(cast, castId, *this)); }

	Datum getProp(const Common::String &propName) override;
	bool hasSpriteProp(const Common::String &propName) override;
	Datum getSpriteProp(int spriteId, const Common::String &propName) override;
	void setSpriteProp(int spriteId, const Common::String &propName, const Datum &value) override;
	Graphics::MacWidget *createWidget(Common::Rect &bbox, Channel *channel, SpriteType spriteType) override;

	void idle() override;
	void play(int spriteId = 0);
	void pause();
	void stop();
	void preLoadBuffer();
	void forcePreloadCuepoints();
	int isPastCuePoint(const Datum &cuePoint);
	int getError() const;
	Common::String getErrorString() const;

protected:
	void changed(const Common::String &propName) override;

private:
	enum State {
		kStopped = 0,
		kPreloading = 1,
		kPreloaded = 2,
		kPlaying = 3,
		kPaused = 4,
		kDone = 5,
		kError = 9,
		kLoadingHeader = 10,
		kLoadingCuePoints = 11,
		kSkippingOtherHeader = 12
	};

	enum Error {
		kNoError,
		kFileNotFound,
		kNoConnection,
		kInvalidMedia,
		kNoChannel,
		kChannelOutOfRange,
		kReadError,
		kUnknownFormat
	};

	bool isPlaying() const { return _state == kPlaying || _state == kPaused; }
	void setError(Error error);
	void startLoading();
	void loadHeader();
	bool loadMPEGHeader(Common::SeekableReadStream &stream);
	bool loadSoundHeader();
	uint32 loadID3Tags(Common::SeekableReadStream &stream);
	void startPlaying();
	int getTime(bool &isAtEnd);
	double getDuration() const;

	int _state = kStopped;
	Error _error = kNoError;
	bool _playsWhenLoaded = false;
	int _soundChannel = 0;		// The one in use
	int _spriteId = 0;			// Which has started the sound
	Common::SharedPtr<SWACastMember *> _self;	// For the sprites, which can live longer

	// Of the last file which was loaded
	bool _hasHeader = false;
	SWAHeader _header;
	int _mpegLayer = 0;
	Datum _id3Tags;
};

} // End of namespace Director

#endif

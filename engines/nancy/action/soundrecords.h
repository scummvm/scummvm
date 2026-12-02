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

 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.

 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#ifndef NANCY_ACTION_SOUNDRECORDS_H
#define NANCY_ACTION_SOUNDRECORDS_H

#include "engines/nancy/action/actionrecord.h"

namespace Nancy {
namespace Action {

// Reads a Nancy13+ sound block: a list of candidate names, one of which is picked
// at random, followed by the shared channel/loop/volume fields. A block with no
// names carries no sound at all and stops after the count. Also resolves the
// picked sound's subtitle, which Nancy13+ keys off the sound name.
void readMultiNameSound(Common::SeekableReadStream &stream, SoundDescription &sound, Common::String &ccText);

// Sets the volume for a particular channel.
class SetVolume : public ActionRecord {
public:
	void readData(Common::SeekableReadStream &stream) override;
	void execute() override;

	uint16 channel = 0;
	byte volume = 0;

	Common::String getRecordExtraInfo() const override { return Common::String::format("Channel %u, volume %u", channel, volume); }

protected:
	Common::String getRecordTypeName() const override { return "SetVolume"; }
};

// Nancy14 AR 150. Changes the volume of a movie that is already loaded,
// addressed by its filename.
class SetMovieVolume : public ActionRecord {
public:
	void readData(Common::SeekableReadStream &stream) override;
	void execute() override;

	Common::Path movieName;
	byte volume = 0;

protected:
	Common::String getRecordTypeName() const override { return "SetMovieVolume"; }
};

// Nancy 11+ AR 147. Linearly ramps a channel's volume down to 0 over
// the given time, then stops execution.
class FadeSoundToSilence : public ActionRecord {
public:
	void readData(Common::SeekableReadStream &stream) override;
	void execute() override;

	uint16 channel = 0;
	uint32 fadeTimeMs = 0;

protected:
	Common::String getRecordTypeName() const override { return "FadeSoundToSilence"; }

private:
	uint32 _startTime = 0;
	uint16 _startVolume = 0;
};

// Nancy 11+ AR 156. Adjusts a playing 3D sound's position and/or its
// min/max audible distance. A field set to kNoChange is left untouched.
class Update3DSound : public ActionRecord {
public:
	void readData(Common::SeekableReadStream &stream) override;
	void execute() override;

	static const int32 kNoChange = 10000;

	uint16 _channelID = 0;
	int32 _posX = 0;
	int32 _posY = 0;
	int32 _posZ = 0;
	int32 _minDistance = 0;
	int32 _maxDistance = 0;

protected:
	Common::String getRecordTypeName() const override { return "Update3DSound"; }
};

// Added in Nancy12 (AR 168). Sets a 3D-sound position from a set of coordinates,
// most likely the global listener position.
class Set3DSoundListenerPosition : public ActionRecord {
public:
	void readData(Common::SeekableReadStream &stream) override;
	void execute() override;

	int32 _posX = 0;
	int32 _posY = 0;
	int32 _posZ = 0;

protected:
	Common::String getRecordTypeName() const override { return "Set3DSoundListenerPosition"; }
};

// Used for sound effects. From nancy3 up it includes 3D sound data, which lets
// the sound move in 3D space as the player rotates/changes scenes. Also supports
// changing the scene and/or setting a flag
class PlaySound : public ActionRecord {
public:
	PlaySound() {}
	~PlaySound() { delete _soundEffect; }

	void readData(Common::SeekableReadStream &stream) override;
	void execute() override;

	SoundDescription _sound;
	SoundEffectDescription *_soundEffect = nullptr;
	bool _changeSceneImmediately = false;
	SceneChangeDescription _sceneChange;
	FlagDescription _flag;

	// Nancy13+: a list of flags (was a single flag) and a multi-name random sound.
	Common::Array<FlagDescription> _flags;
	byte _afterSoundAction = 0;	// Nancy13+: 1 dismisses the text box overlay
	uint32 _channelSerial = 0;	// tells whether another sound has been loaded on the channel since

	// Subtitle shown in the game textbox while the sound plays. In Nancy13+ this
	// is resolved from the sound name (see readDataNancy13); earlier games store
	// it explicitly in the closed-caption records below.
	Common::String _ccText;

	Common::String getRecordExtraInfo() const override;

protected:
	Common::String getRecordTypeName() const override;

	void readDataNancy13(Common::SeekableReadStream &stream);
	void applyAfterSoundAction();
};

// The same as PlaySound, but with the addition of captioning text,
// which gets displayed inside the Textbox.
class PlaySoundCC : public PlaySound {
public:
	void readData(Common::SeekableReadStream &stream) override;
	void execute() override;

	void readCCText(Common::SeekableReadStream &stream, Common::String &out);

protected:
	Common::String getRecordTypeName() const override;
};

// Short version of PlaySoundCC, no event flag
class PlaySoundTerse : public PlaySoundCC {
public:
	void readData(Common::SeekableReadStream &stream) override;

protected:
	Common::String getRecordTypeName() const override { return "PlaySoundTerse"; }
};

// Short version of PlaySoundCC, with event flag
class PlaySoundEventFlagTerse : public PlaySoundCC {
public:
	void readData(Common::SeekableReadStream &stream) override;

protected:
	Common::String getRecordTypeName() const override { return "PlaySoundEventFlagTerse"; }
};

// Used for sounds that pan left-right depending on the scene background frame.
// Only used in The Vampire Diaries; later games use PlaySound's 3D sound capabilities instead
class PlaySoundFrameAnchor : public ActionRecord {
public:
	void readData(Common::SeekableReadStream &stream) override;
	void execute() override;

	SoundDescription _sound;

protected:
	Common::String getRecordTypeName() const override;
};

// Plays a sound effect; has multiple hotspots, one per scene background frame.
// Used in exactly two places; one scene in tvd, and one in nancy1
class PlaySoundMultiHS : public ActionRecord {
public:
	void readData(Common::SeekableReadStream &stream) override;
	void execute() override;

	SoundDescription _sound; // 0x0
	SceneChangeDescription _sceneChange; // 0x22
	FlagDescription _flag; // 0x2A
	Common::Array<HotspotDescription> _hotspots; // 0x31

	bool canHaveHotspot() const override { return true; }
	
	Common::String getRecordExtraInfo() const override { return Common::String::format("Scene %d", _sceneChange.sceneID); }
protected:
	Common::String getRecordTypeName() const override { return "PlaySoundMultiHS"; }
};

// Stops a sound if it's loaded and playing. Used very rarely, as sounds (usually)
// get auto-stopped on a scene change
class StopSound : public ActionRecord {
public:
	void readData(Common::SeekableReadStream &stream) override;
	void execute() override;

	uint _channelID;
	SceneChangeWithFlag _sceneChange;

protected:
	Common::String getRecordTypeName() const override { return "StopSound"; }
};

// Same as PlaySound, except it randomly picks between one of several provided
// sound files; all other settings for the sound are shared. The played sound is
// chosen when the record is loaded.
class PlayRandomSound : public PlaySound {
public:
	void readData(Common::SeekableReadStream &stream) override;

	Common::Array<Common::String> _soundNames;

	uint _selectedSound = 0;

protected:
	Common::String getRecordTypeName() const override { return "PlayRandomSound"; }
};

// Short version of PlayRandomSound, but ALSO supports closed captioning text.
// The played sound is chosen at random when the record is loaded.
class PlayRandomSoundTerse : public PlaySoundTerse {
public:
	void readData(Common::SeekableReadStream &stream) override;

	Common::Array<Common::String> _soundNames;
	Common::Array<Common::String> _ccTexts;

	uint _selectedSound = 0;

protected:
	Common::String getRecordTypeName() const override { return "PlayRandomSoundTerse"; }
};

// Same as PlaySound, except it discards the filename provided in the data.
// Instead, it takes the current value of an item in TableData, and appends that
// value to the end of the base filename provided in the TABL chunk. Does not contain
// any CC text inside the record data; instead, that also gets copied over from TABL.
class TableIndexPlaySound : public PlaySoundCC {
public:
	void readData(Common::SeekableReadStream &stream) override;
	void execute() override;

protected:
	Common::String getRecordTypeName() const override { return "TableIndexPlaySound"; }

	uint16 _tableIndex = 0;
	int16 _lastIndexVal = -1;
};

// Nancy14 sequenced sound player (AR 143 ConcatSound / 144 MultiSound): plays a
// list of grouped sounds one after another on a shared channel, then optionally
// changes scene. ConcatSound keeps a set of event flags per group, MultiSound one
// shared set.
class ConcatMultiSound : public ActionRecord {
public:
	void readData(Common::SeekableReadStream &stream) override;
	void execute() override;

protected:
	struct SequencedSound {
		Common::String name;
		byte flag = 0;		// when set, this sound's subtitle ends its line
		int16 delay = 0;	// seconds to hold after the sound starts
	};

	struct SoundGroup {
		Common::Array<SequencedSound> sounds;
		Common::Array<FlagDescription> flags;	// ConcatSound only
	};

	// Selects how a group's subtitle is presented. The original picks between two
	// textbox surfaces, which are the same textbox here, so only the value that
	// suppresses the subtitle entirely is acted on.
	static const byte kSubtitleModeNone = 3;

	// Flags stored per group (ConcatSound) or as one shared set (MultiSound).
	virtual bool perGroupFlags() const = 0;

	void showGroupSubtitle();
	void startCurrentSound();

	Common::Array<SoundGroup> _groups;
	Common::Array<FlagDescription> _sharedFlags;	// MultiSound only
	SoundDescription _sound;
	int16 _exitSceneID = kNoScene;
	byte _subtitleMode = 0;

	// Runtime state
	uint _currentGroup = 0;
	uint _currentSound = 0;
	bool _soundStarted = false;
	uint32 _delayEnd = 0;
};

class ConcatSound : public ConcatMultiSound {
protected:
	bool perGroupFlags() const override { return true; }
	Common::String getRecordTypeName() const override { return "ConcatSound"; }
};

class MultiSound : public ConcatMultiSound {
protected:
	bool perGroupFlags() const override { return false; }
	Common::String getRecordTypeName() const override { return "MultiSound"; }
};

} // End of namespace Action
} // End of namespace Nancy

#endif // NANCY_ACTION_NAVIGATIONRECORDS_H

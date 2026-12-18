/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, version 3 of the License.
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

/*
 * Based on G-Engine (https://github.com/kromenak/gengine),
 * Copyright (C) Clark Kromenaker and the G-Engine contributors.
 */

// Represents a "Soundtrack" asset, used to create dynamic musical
// scores for game locales using music snippets and node-based logic.
//
// In-memory representation of ".STK" files.
//
#ifndef GK3_GK3_AUDIO_SOUNDTRACK_H
#define GK3_GK3_AUDIO_SOUNDTRACK_H

#include "gk3/Engine/Assets/Asset.h"

#include "common/str.h"
#include "common/array.h"

#include "gk3/Engine/Audio/AudioManager.h"
#include "math/vector3d.h"

namespace GK3 {

class GKObject;
struct IniSection;

// Specifies how a soundtrack node behaves when the soundtrack stops prematurely.
enum class StopMethod {
	PlayToEnd, // Wait until the sound finishes playing.
	FadeOut,   // Fade out (using fadeOutTimeMs).
	Immediate  // Stop playing immediately.
};

struct SoundtrackNodeResults {
	PlayingSoundHandle soundHandle;
	StopMethod stopMethod = StopMethod::PlayToEnd;
	int fadeOutTimeMs = 0;
	GKObject *followObj = nullptr;
};

class Soundtrack;

struct SoundtrackNode {
	// Number of times node will execute before being ignored.
	// For example, if set to "1", node only executes first time through node list.
	// If set to 2, node only executes first two times through node list.
	// A value of zero means it will always execute.
	int repeat = 0;

	// Percent chance this node will be executed. Should be 1-100.
	// Repeat count is still decremented if node is not executed due to random!
	int random = 100;

	virtual ~SoundtrackNode() {}

	virtual int Execute(Soundtrack *soundtrack, SoundtrackNodeResults &outResults) = 0;
	virtual bool IsLooping() { return false; }
};

struct WaitNode : public SoundtrackNode {
	// Amount of time to wait. For a fixed/constant wait time, only set "min" value.
	// If both are set, wait time is randomly chosen from range.
	int minWaitTimeMs = 0;
	int maxWaitTimeMs = 0;

	int Execute(Soundtrack *soundtrack, SoundtrackNodeResults &outResults) override;
};

struct SoundNode : public SoundtrackNode {
	// Name of audio asset to play.
	Common::String soundName;

	// Volume to play at; a percent 0-100.
	int volume = 100;

	// If true, this node loops.
	// A looping node stops any subsequent node from running!
	bool loop = false;

	// If non-zero, sound will fade in over X milliseconds.
	int fadeInTimeMs = 0;

	// Indicates how this node behaves if the Soundtrack is stopped during playback.
	StopMethod stopMethod = StopMethod::PlayToEnd;
	int fadeOutTimeMs = 0;

	// If true, this is a 3D sound.
	bool is3d = false;

	// Min and max distances for 3D sound volume.
	// Negative values mean "use the audio manager's defaults".
	float minDist = -1.0f;
	float maxDist = -1.0f;

	// The position of a 3D sound.
	Math::Vector3d position;

	// For 3D sounds, a model in the scene to follow. Sound plays at center of bounding box.
	// If empty, or model is not found, 3D position is used instead.
	Common::String followModelName;

	bool IsLooping() override { return loop; }
	int Execute(Soundtrack *soundtrack, SoundtrackNodeResults &outResults) override;
};

struct PrsNode : public SoundtrackNode {
	// I believe PRS stands for "Pick Random Sound"
	// So basically, PRS consists of multiple sound nodes, one of which is picked at random.
	Common::Array<SoundNode *> soundNodes;

	~PrsNode() override {
		for (SoundNode *node : soundNodes) {
			delete node;
		}
	}

	int Execute(Soundtrack *soundtrack, SoundtrackNodeResults &outResults) override;
};

class Soundtrack : public Asset {
	TYPEINFO_SUB(Soundtrack, Asset);

public:
	Soundtrack(const Common::String &name, AssetScope scope) : Asset(name, scope) {}
	~Soundtrack();

	void Load(AssetData &data);

	AudioType GetSoundType() const { return mSoundType; }
	const Common::Array<SoundtrackNode *> &GetNodes() const { return mNodes; }

private:
	// Soundtracks are usually music, but can be overridden for some cases.
	// This dictates what channel sounds play on in the audio system.
	AudioType mSoundType = AudioType::Music;

	// A soundtrack is a list of nodes that play audio or wait X seconds.
	Common::Array<SoundtrackNode *> mNodes;

	SoundNode *ParseSoundNodeFromSection(IniSection &section);
};

} // namespace GK3

#endif

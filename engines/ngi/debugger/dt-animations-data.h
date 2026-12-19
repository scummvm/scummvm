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

#ifndef NGI_DT_ANIMATIONS_DATA_H
#define NGI_DT_ANIMATIONS_DATA_H

#include "common/array.h"
#include "common/hashmap.h"
#include "common/rect.h"
#include "common/str.h"

namespace Graphics {
class ManagedSurface;
}

namespace NGI {

class AniObject;
class Movement;
class NGIArchive;
class Phase;
class Scene;
class Statics;

namespace DT {

// The data layer of the Animations tool: no ImGui in here. The game is only read.

/** Where the definitions of a scene come from */
enum AnimSceneSource {
	kAnimSceneMemory,	// the scene is in memory (the running one, or one the engine keeps loaded)
	kAnimScenePrivate,	// a copy made by the tool from the archive of the scene
	kAnimSceneNone		// not available (the game has no way to read it without entering it)
};

struct AnimSceneInfo {
	int sceneId = 0;
	Common::String name;
	bool current = false;
	AnimSceneSource source = kAnimSceneNone;
};

/** An animated object by ids: the tool keeps these, never a pointer, over the frames */
struct AnimRef {
	int sceneId = 0;
	int objectId = 0;
	int copyId = 0;

	bool operator==(const AnimRef &other) const {
		return sceneId == other.sceneId && objectId == other.objectId && copyId == other.copyId;
	}
};

struct AnimObjectInfo {
	AnimRef ref;
	Common::String name;
	Common::Point pos;
	float z = 0.0f;
	int flags = 0;
	int objectFlags = 0;
	bool mirror = false;
	bool visible = false;
	bool hero = false;
	uint staticsCount = 0;
	uint movementsCount = 0;
	int curStaticsId = 0;
	int curMovementId = 0;
	int curFrame = -1;
};

struct AnimStaticsInfo {
	int id = 0;
	Common::String name;
	Common::Point size;
	Common::Point anchor;
	Common::Point offset;
	Common::Rect rect;
	int flags = 0;
	int alpha = 0;
	bool mirror = false;
	int mirrorBase = 0;
	bool loaded = false;
};

struct AnimMovementInfo {
	int id = 0;
	Common::String name;
	uint phases = 0;
	int objectFlags = 0;
	int flags = 0;
	int loopDelay = 0;
	int link = 0;
	int fromId = 0;
	int toId = 0;
	Common::String fromName;
	Common::String toName;
	Common::Point prevStep;
	Common::Point nextStep;
	int mirrorOfId = 0;
	bool flip = false;
	int durationMs = 0;
	Common::String label;
};

struct AnimPhaseInfo {
	int index = 0;
	float dx = 0.0f;
	float dy = 0.0f;
	// the top left of the picture, the phase 0 at 0, 0 (the sum of the offsets)
	Common::Point topLeft;
	Common::Point size;
	Common::Point anchor;
	Common::Rect rect;
	int delay = 0;
	int durationMs = 0;
	int flags = 0;
	int field7C = 0;
	int commandKind = -1;
	int commandMessage = 0;
	/** the message of the phase and the second one (builds of 2000), 0 for none */
	int message = 0;
	int secondMessage = 0;
	int soundId = 0;
	bool end = false;
	bool loaded = false;
};

/** What the real object shows now: read only */
struct AnimLiveState {
	bool found = false;
	bool moving = false;
	int staticsId = 0;
	int movementId = 0;
	int frame = -1;
	int frames = 0;
	int flags = 0;
	bool mirror = false;
	bool cycled = false;
	bool reverse = false;
	Common::Point pos;
};

/** One picture of the animation as the tool draws it, with where it goes relative to the others */
struct AnimPicture {
	Common::Point topLeft;
	Common::Point size;
	Common::Point anchor;
};

// dt-animations-aw.cpp: the repositories of lostpilots and vladimir
Scene *awRepositoryScene(int repositoryId);
Common::String awIdName(int id);
void awRepositories(Common::Array<AnimSceneInfo> &result);

// dt-animations-newrobinson.cpp: the scripts of New Robinson
void nrScenes(Common::Array<AnimSceneInfo> &result);
bool nrObjects(int sceneId, Common::Array<AnimObjectInfo> &result);
bool nrMovements(const AnimRef &ref, Common::Array<AnimMovementInfo> &result);
bool nrPhases(const AnimRef &ref, int movementId, Common::Array<AnimPhaseInfo> &result);
AnimLiveState nrLive(const AnimRef &ref);
bool nrRenderPhase(const AnimRef &ref, int movementId, int phase, Graphics::ManagedSurface &out);

class AnimData {
public:
	AnimData();
	~AnimData();

	/** The scenes of the project; the running one is marked */
	Common::Array<AnimSceneInfo> scenes();
	/** The objects of the scene (a private copy is read when the scene is not in memory) */
	bool objects(int sceneId, Common::Array<AnimObjectInfo> &result);
	bool statics(const AnimRef &ref, Common::Array<AnimStaticsInfo> &result);
	bool movements(const AnimRef &ref, Common::Array<AnimMovementInfo> &result);
	bool phases(const AnimRef &ref, int movementId, Common::Array<AnimPhaseInfo> &result);
	AnimLiveState live(const AnimRef &ref);

	/** Draws the picture into `out` (32 bit RGBA, made here, picture size); false without a picture */
	bool renderStatics(const AnimRef &ref, int staticsId, Graphics::ManagedSurface &out);
	bool renderPhase(const AnimRef &ref, int movementId, int phase, Graphics::ManagedSurface &out);

	/** A hash of the pixels, for the self test */
	static uint32 checksum(const Graphics::ManagedSurface &surface);
	/** The name of an id from the id lists of the project (or gameobj.h), empty when none */
	Common::String idName(int id);
	/** The private scene is freed (the tool does it when the window closes) */
	void dropPrivate();
	/** The reason the last call returned false */
	const Common::String &lastError() const { return _error; }
	/** What the game offers: the text for the window */
	Common::String describeSupport() const;

private:
	struct PrivateScene;

	struct SceneView {
		Common::Array<AniObject *> anis;
		AnimSceneSource source = kAnimSceneNone;
		bool hero = false;
	};

	bool resolve(int sceneId, SceneView &view, bool allowLoad);
	bool loadPrivate(int sceneId);
	AniObject *find(const AnimRef &ref);
	Scene *memoryScene(int sceneId);
	void fillObject(AniObject *ani, AnimObjectInfo &info, int sceneId, bool isHero);

	PrivateScene *_private = nullptr;
	Common::HashMap<int, Common::String> _names;
	Common::String _error;
};

} // namespace DT
} // namespace NGI

#endif

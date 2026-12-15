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

#ifndef NGI_POPOVICH_OVERRIDES_H
#define NGI_POPOVICH_OVERRIDES_H

#include "ngi/behavior.h"
#include "ngi/gameloader.h"
#include "ngi/interaction.h"
#include "ngi/motion.h"

namespace NGI {

namespace Popovich {

// The classes of the engine with the code of Popovich in place of the common one

class Loader : public GameLoader {
public:
	bool loadScene(int sceneId) override;
	bool setScene(int sceneId, int entranceId, bool fromSave = false) override;
	/** GameLoader_setScene (446540): the queue that runs when the scene is entered */
	virtual MessageQueue *entranceQueue(Scene *scene, const Entrance &entrance, bool fromSave);
	/** The commands that the copy of the entrance queue gets at its end */
	virtual void finishEntranceQueue(MessageQueue *copy) {}
	/** The scene, the interactions and the inventory of the project file */
	virtual void createSceneFromXml(GameVar *node);
	virtual void loadInteractionsXml(GameVar *node);
	virtual void loadInventoryXml(GameVar *node);
	bool preloadScene(int sceneId, int entranceId) override;
	bool unloadScene(int sceneId) override;
	bool updateContent(int counterdiff) override;
	void saveScenePicAniInfos(int sceneId) override;
	bool readSavegame(Common::SeekableReadStream &stream) override;
	bool writeSavegame(Scene *sc, const char *fname, const Common::String &description, bool isAutosave = false) override;
	void addVar(GameVar *var, GameVar *subvar) override;
};

class Behavior : public BehaviorController {
public:
	~Behavior() override;

	void initBehavior(Scene *scene, GameVar *var) override;
	void updateBehavior(BehaviorAni &behaviorInfo, BehaviorAnim &entry) override;
	void updateStaticAniBehavior(AniObject &ani, int delay, const BehaviorAnim &beh) override;
	bool holdsStaticAni(const BehaviorAni &beh) override;
	BehaviorMove *getAniQueue(AniObject *ani, int id1, int id2) override;
};

class Interactions : public InteractionController {
public:
	void sortInteractions(int sceneId) override;
	bool handleInteraction(AniObject *subj, VisibleObject *obj, int invId) override;
};

class Motion : public MctlCompound {
public:
	MessageQueue *startMove(AniObject *subj, float x, float y, int fuzzyMatch, int staticsId, bool mirror = false) override;
	MessageQueue *makeQueue(AniObject *subj, float x, float y, int fuzzyMatch, int staticsId, bool mirror = false) override;
};

} // End of namespace Popovich

} // End of namespace NGI

#endif

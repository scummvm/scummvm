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


#ifndef NGI_DOBRYNYA_OVERRIDES_H
#define NGI_DOBRYNYA_OVERRIDES_H

#include "ngi/adv/popovich/overrides.h"

namespace NGI {

namespace Dobrynya {

// The classes of the engine with the code of Dobrynya in place of the one of Popovich

class Loader : public Popovich::Loader {
public:
	MessageQueue *entranceQueue(Scene *scene, const Entrance &entrance, bool fromSave) override;
	void finishEntranceQueue(MessageQueue *copy) override;
	void createSceneFromXml(GameVar *node) override;
	void loadInteractionsXml(GameVar *node) override;
	void loadInventoryXml(GameVar *node) override;
};

class Interactions : public Popovich::Interactions {
public:
	bool handleInteraction(AniObject *subj, VisibleObject *obj, int invId) override;
};

class Motion : public Popovich::Motion {
public:
	MessageQueue *startMove(AniObject *subj, float x, float y, int fuzzyMatch, int staticsId, bool mirror = false) override;
	MessageQueue *makeQueue(AniObject *subj, float x, float y, int fuzzyMatch, int staticsId, bool mirror = false) override;
	using MctlCompound::makeQueue;
};

} // End of namespace Dobrynya

} // End of namespace NGI

#endif

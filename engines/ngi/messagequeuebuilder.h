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

#ifndef NGI_MESSAGEQUEUEBUILDER_H
#define NGI_MESSAGEQUEUEBUILDER_H

#include "common/str.h"

#include "ngi/vector2.h"

namespace NGI {

class Command;
class MessageQueue;
class Scene;

// CMessageQueueBuilder: fills a queue with commands for the scene code (ids become names)
class MessageQueueBuilder {
public:
	MessageQueueBuilder() : _queue(nullptr) {}

	MessageQueue *createMessageQueue(Scene *scene, bool deleteAfter);
	void setMessageQueue(MessageQueue *queue) { _queue = queue; }

	// pos -1 appends the command, else it is inserted at pos
	void addCmdShowAni(uint aniId, uint staticId, uint moveId, uint sceneId, Vector3 pos, int position, bool wait, bool mirror, int copy);
	void addCmdShowPic(uint objId, uint sceneId, Vector3 pos, int position, bool wait, int copy);
	void addCmdHide(uint objId, uint sceneId, int position, bool wait, int copy);
	void addCmdStartMove(uint aniId, uint moveId, bool cycled, bool mirror, bool reverse, int stopFrame, int startFrame, int position, bool wait,
		int copy);
	void addCmdStartSliding(uint aniId, uint moveId, Vector2 step, bool cycled, bool mirror, int stopFrame, int position, bool wait, int copy);
	void addCmdTalk(uint dialogPartId, uint sceneId, int position, bool wait);
	void addCmdMessage(uint sceneId, const Common::String &msg, const Common::String &param, int position, bool wait);
	void addCmdSetScene(uint sceneId, uint entranceId, int push, int position, bool wait);
	void addCmdSound(uint soundId, bool cycled, bool stop, int position, bool wait);
	void addCmdSetVesInteraction(const Common::String &interaction, uint sceneId, uint objId, int ves, int position, bool wait);
	void addCmdSetImpInteraction(const Common::String &id, float impMax, float impMin, int position, bool wait);
	void addCmdSetActiveInteraction(const Common::String &interaction, uint sceneId, uint objId, float act, float add, int position, bool wait);
	void addCmdMovie(const Common::String &fileName, bool dontStretch, bool finalMovie, int position, bool wait);
	void addCmdAddInvItem(const Common::String &id, int position, bool wait);
	void addCmdRemoveInvItem(const Common::String &id, int position, bool wait);
	void addCmdRemoveAllInvItems(int position, bool wait);
	void addCmdFade(int state, float alpha, int delayIn, int delayOut, int delayWait, int position, bool wait);
	void addCmdEnableBhvrAni(uint aniId, bool enable, uint moveId, int position, bool wait);
	void addCmdEnableBhvrSound(uint soundId, bool enable, int position, bool wait);
	void addCmdSetFlags(uint sceneId, uint objId, int flags, int position, bool wait, int copy);
	void addCmdPopScene(int position, bool wait);
	void addCmdPause(float delay, int position, bool wait);
	void addCmdStopMovement(uint aniId, uint moveId, int position, bool wait, int copy);
	void addCmdQueue(uint queueId, uint sceneId, const Common::String &interrupt, int position, bool wait);
	void addCmdStatic(uint aniId, uint staticId, int position, bool wait, int copy);

private:
	Command *newCommand(int kind, bool wait);
	void place(Command *command, int position);
	void setParamString(Command *command, const char *name, const Common::String &value);
	void setParamBool(Command *command, const char *name, bool value);
	void setParamName(Command *command, const char *name, uint id);

	MessageQueue *_queue; // +8
};

} // End of namespace NGI

#endif

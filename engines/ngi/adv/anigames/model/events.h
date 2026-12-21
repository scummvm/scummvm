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

#ifndef NGI_ADV_ANIGAMES_MODEL_EVENTS_H
#define NGI_ADV_ANIGAMES_MODEL_EVENTS_H

#include "common/array.h"
#include "common/str.h"

namespace NGI {

namespace AniGames {

// A line of the table of the game events (Event_findInfo 43E360, table unk_470440)
struct EventInfo {
	enum Kind {
		kScreen = 0,
		kMessage = 1,
		kClient = 2
	};

	int _id;
	int _kind;
	// the text keys of the message and of its help
	const char *_sound;
	const char *_help;
	// the adviser of a message, the game of a client event, -1 for none
	int _param;
};

// An event of the queue (EventQueue_push 43DF90)
struct Event {
	int _id = 0;
	// the adviser of a message, the game of a client event (the table has -1 for the deal events)
	int _param = -1;
	// the deal of the text and the name of the object that the text speaks of
	int _deal = 0;
	Common::String _name;
	// the numbers of the message: <price>, <prize>, <mems>, <count>, <members>, <goal>
	int _price = 0;
	int _prize = 0;
	int _mems = 0;
	int _count = 0;
	int _members = 0;
	int _goal = 0;
	// the answer of the dialog is written here (the dwords +12 of the event)
	int *_answer = nullptr;
};

// The queue of the events that the screens show in turn (EventQueue 482CD4, ctor 43DE60)
class EventQueue {
public:
	// what the queue asks of the screens
	class Host {
	public:
		virtual ~Host() {}

		// Office_getAdviser then the slot 2 of the adviser: the adviser wants the message
		virtual bool adviserActive(int adviser) = 0;
		// Screen_show of the message screen (482F4C)
		virtual void showMessage(const Event &event, const EventInfo &info) = 0;
		// Screen_show of the screen of the deal events (482F50)
		virtual void showScreen(const Event &event, const EventInfo &info) = 0;
		// GameServer_startClient
		virtual void startClient(int game) = 0;
	};

	~EventQueue();

	// Event_findInfo: the first line of the table with the id
	static const EventInfo *findInfo(int id);

	// EventQueue_push
	Event *push(int id);
	// EventQueue_front
	Event *front() { return _events.empty() ? nullptr : _events[0]; }
	bool empty() const { return _events.empty(); }
	uint size() const { return _events.size(); }
	// EventQueue_process: the first event goes to its screen and leaves the queue
	void process(Host &host);
	// EventQueue_clear
	void clear();

private:
	Common::Array<Event *> _events;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif

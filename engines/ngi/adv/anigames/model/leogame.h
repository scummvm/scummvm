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

#ifndef NGI_ANIGAMES_MODEL_LEOGAME_H
#define NGI_ANIGAMES_MODEL_LEOGAME_H

#include "common/ptr.h"

#include "ngi/adv/anigames/inifile.h"
#include "ngi/adv/anigames/model/book.h"
#include "ngi/adv/anigames/model/dealtable.h"
#include "ngi/adv/anigames/model/equipeditor.h"
#include "ngi/adv/anigames/model/equipment.h"
#include "ngi/adv/anigames/model/events.h"
#include "ngi/adv/anigames/model/fire.h"
#include "ngi/adv/anigames/model/funds.h"
#include "ngi/adv/anigames/model/gameclock.h"
#include "ngi/adv/anigames/model/gamemodel.h"
#include "ngi/adv/anigames/model/goals.h"
#include "ngi/adv/anigames/model/grid.h"
#include "ngi/adv/anigames/model/mapobjects.h"
#include "ngi/adv/anigames/model/mapview.h"
#include "ngi/adv/anigames/model/mathconst.h"
#include "ngi/adv/anigames/model/office.h"
#include "ngi/adv/anigames/model/random.h"
#include "ngi/adv/anigames/model/scenario.h"
#include "ngi/adv/anigames/model/status.h"
#include "ngi/adv/anigames/model/yeardata.h"
#include "ngi/adv/anigames/resources.h"

namespace NGI {

namespace AniGames {

// The game of Leo.exe: the objects behind the singletons 482C78 to 482CD8 (Game_initNew 4211A0)
class LeoGame {
public:
	// What the game asks of the screens
	class Host : public EventQueue::Host, public EndCheck::Host, public AdviserHost, public CellCursor::Host {
	};

	LeoGame(Resources *resources, HiResTimer *timer, Host *host, const IniFile &leo);
	~LeoGame();

	// Game_initNew (4211A0): the .cod files and the first state
	bool initNew();
	// Game_startNew (4219D0), Game_resetForLoad (4213B0): the state of a new game of the difficulty
	bool startNew(int difficulty);
	// Game_resetForLoad (4213B0): the state of a new game of the difficulty that the game has
	bool resetForLoad() { return startNew(_mode); }
	// Game_update (421720)
	void update() { _model->update(); }
	// Game_serialize (4215B0)
	void save(Common::WriteStream &stream) { _model->save(stream); }
	void load(Common::ReadStream &stream) { _model->load(stream); }

	// the options of Leo.ini [settings]
	bool _safeCursor = false;
	bool _messages = true;

	int mode() const { return _mode; }
	// the option of the messages is read by the objects and the office
	void setMessages(bool on) {
		_messages = on;
		_objects->setMessages(on);
		_office->setMessages(on);
	}

	Resources *_resources;
	const IniFile &_ini;
	MathConstants _math;
	IniFile _geo;
	ResourceMaps _maps;
	Grid _grid;
	Funds _funds;
	DealTable _table;
	Equipment _equipment;
	MiscConstants _misc;
	BookArticles _book;
	LeoStatus _leo;
	ScenarioState _state;
	ViewFlags _flags;
	StatusText _status;
	EventQueue _events;
	LcgRandom _random;
	MapView _view;
	Common::ScopedPtr<GameClock> _clock;
	Common::ScopedPtr<MapObjects> _objects;
	Common::ScopedPtr<YearData> _year;
	Common::ScopedPtr<FundRecords> _records;
	Common::ScopedPtr<Deals> _deals;
	Common::ScopedPtr<EndCheck> _end;
	Common::ScopedPtr<AdviserOffice> _office;
	Common::ScopedPtr<Fire> _fire;
	Common::ScopedPtr<ScenarioEvents> _scenario;
	Common::ScopedPtr<EquipEditor> _editor;
	Common::ScopedPtr<Goals> _goals;
	Common::ScopedPtr<GameModel> _model;
	Common::ScopedPtr<Selection> _selection;
	Common::ScopedPtr<CellCursor> _cursor;
	Common::ScopedPtr<MapQuery> _query;

private:
	// the queue of the game for the records of the funds (EventQueue_push 43DF90)
	class QueueSink : public EventSink {
	public:
		explicit QueueSink(EventQueue *queue) : _queue(queue) {}

		void pushEvent(int id) override { _queue->push(id); }

	private:
		EventQueue *_queue;
	};

	// the parts of the saved game that the screens keep, and the frame of the map view
	class ModelHost : public GameModel::Host {
	public:
		explicit ModelHost(LeoGame *game) : _game(game) {}

		bool adviserActive(int adviser) override { return _game->_host->adviserActive(adviser); }
		void showMessage(const Event &event, const EventInfo &info) override { _game->_host->showMessage(event, info); }
		void showScreen(const Event &event, const EventInfo &info) override { _game->_host->showScreen(event, info); }
		void startClient(int game) override { _game->_host->startClient(game); }
		void updateMapView() override { _game->_view.tick(); }
		void savePart(Part part, Common::WriteStream &stream) override;
		void loadPart(Part part, Common::ReadStream &stream) override;

	private:
		LeoGame *_game;
	};

	class ClockHost : public GameClock::Host {
	public:
		explicit ClockHost(LeoGame *game) : _game(game) {}

		bool eventRunning() const override { return _game->_state._running; }
		int gameMode() const override { return _game->_mode; }
		void setStatus(const Common::String &text) override { _game->_status.set(text); }

	private:
		LeoGame *_game;
	};

	bool loadCods();

	Host *_host;
	ClockHost _clockHost;
	ModelHost _modelHost;
	QueueSink _sink;
	// the difficulty, 0 to 2 (the dword +8 of the game)
	int _mode = 2;
	IniFile _finance;
	IniFile _dealsCod;
	IniFile _equipCod;
	IniFile _fundsCod;
	IniFile _officeCod;
	IniFile _scenarioCod;
	IniFile _mathCod;
};

// The options are keys of the target; Leo.ini [settings] and then the original give the defaults
bool readSetting(const IniFile &ini, const char *key, bool missing);
void writeSetting(const char *key, bool value);

} // End of namespace AniGames

} // End of namespace NGI

#endif

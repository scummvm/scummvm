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

#include "common/config-manager.h"

#include "ngi/ngi32.h"
#include "ngi/adv/anigames/model/leogame.h"

namespace NGI {

namespace AniGames {

namespace {

// the .cod file of the data folders, decoded
bool loadCod(const Resources &resources, const char *name, IniFile &ini) {
	Common::Path path;

	if (!resources.folders().find(name, path) || !ini.load(path))
		return false;

	ini.setDecode(true);

	return true;
}

int textWidth(const FontData *font, const char *text) {
	return ngiGetTextWidth(&font->_info, text);
}

}

// MapView_ctor (422460): a key that is not in the file keeps the default
bool readSetting(const IniFile &ini, const char *key, bool missing) {
	if (ConfMan.hasKey(key))
		return ConfMan.getBool(key);

	return ini.hasKey("settings", key) ? ini.getInt("settings", key) != 0 : missing;
}

// IniFile_writeInt (45A2E0) of the options
void writeSetting(const char *key, bool value) {
	ConfMan.setBool(key, value);
	ConfMan.flushToDisk();
}

LeoGame::LeoGame(Resources *resources, HiResTimer *timer, Host *host, const IniFile &leo)
	: _resources(resources), _ini(leo), _maps(resources), _grid(&_math), _view(timer, &_flags, readSetting(leo, "smooth_nav", true), readSetting(leo, "smooth_lay", true)),
	_host(host), _clockHost(this), _modelHost(this), _sink(&_events) {
	_clock.reset(new GameClock(timer, resources, &_clockHost));
	_year.reset(new YearData(_clock.get(), &_grid, &_leo, &_funds));
	_records.reset(new FundRecords(&_funds, &_random, &_sink));
	_deals.reset(new Deals(&_funds, &_random));
	_end.reset(new EndCheck(host));
	// Display_init (416010) and Messages_loadOption (43E390)
	_safeCursor = readSetting(leo, "safe_cur", false);
	_messages = readSetting(leo, "messages", false);
	_random = LcgRandom(timer->ticks());
}

LeoGame::~LeoGame() {
}

bool LeoGame::loadCods() {
	Common::Path geoPath;

	return loadCod(*_resources, "finance.cod", _finance) && loadCod(*_resources, "deals.cod", _dealsCod) && loadCod(*_resources, "equip.cod", _equipCod) &&
		loadCod(*_resources, "funds.cod", _fundsCod) && loadCod(*_resources, "office.cod", _officeCod) && loadCod(*_resources, "scenario.cod", _scenarioCod) &&
		loadCod(*_resources, "math.cod", _mathCod) && _resources->folders().find("geo.ini", geoPath) && _geo.load(geoPath);
}

// Game_initNew (4211A0): the objects, then the state of Game_resetForLoad
bool LeoGame::initNew() {
	if (!loadCods())
		return false;

	_clock->addListener(&_grid);
	_clock->addListener(_year.get());
	_grid.addObserver(&_leo);

	MapObjects::Env mapEnv;

	mapEnv._grid = &_grid;
	mapEnv._math = &_math;
	mapEnv._funds = &_funds;
	mapEnv._deals = &_table;
	mapEnv._equipment = &_equipment;
	mapEnv._clock = _clock.get();
	mapEnv._events = &_events;
	mapEnv._misc = &_misc;
	mapEnv._random = &_random;
	mapEnv._maps = &_maps;
	mapEnv._messages = _messages;
	_objects.reset(new MapObjects(mapEnv));
	_state.setEnv(&_funds, _objects.get(), &_grid);
	_editor.reset(new EquipEditor(&_equipment, &_math, _clock.get(), &_funds, _objects.get()));

	AdviserOffice::Env officeEnv;

	officeEnv._clock = _clock.get();
	officeEnv._funds = &_funds;
	officeEnv._records = _records.get();
	officeEnv._deals = _deals.get();
	officeEnv._table = &_table;
	officeEnv._events = &_events;
	officeEnv._objects = _objects.get();
	officeEnv._grid = &_grid;
	officeEnv._scenario = &_state;
	officeEnv._random = &_random;
	officeEnv._host = _host;
	officeEnv._messages = _messages;
	_office.reset(new AdviserOffice(officeEnv));
	_fire.reset(new Fire(_objects.get(), &_random));

	ScenarioEvents::Env scenarioEnv;

	scenarioEnv._clock = _clock.get();
	scenarioEnv._objects = _objects.get();
	scenarioEnv._funds = &_funds;
	scenarioEnv._events = &_events;
	scenarioEnv._fire = _fire.get();
	scenarioEnv._leo = &_leo;
	scenarioEnv._math = &_math;
	scenarioEnv._grid = &_grid;
	scenarioEnv._deals = &_table;
	scenarioEnv._random = &_random;
	_scenario.reset(new ScenarioEvents(scenarioEnv));

	Goals::Env goalsEnv;

	goalsEnv._objects = _objects.get();
	goalsEnv._grid = &_grid;
	goalsEnv._state = &_state;
	goalsEnv._funds = &_funds;
	goalsEnv._table = &_table;
	goalsEnv._deals = _deals.get();
	goalsEnv._records = _records.get();
	goalsEnv._year = _year.get();
	goalsEnv._leo = &_leo;
	goalsEnv._status = &_status;
	goalsEnv._editor = _editor.get();
	goalsEnv._math = &_math;
	goalsEnv._clock = _clock.get();
	goalsEnv._resources = _resources;
	_goals.reset(new Goals(goalsEnv));

	GameModel::Parts parts;

	parts._clock = _clock.get();
	parts._grid = &_grid;
	parts._leo = &_leo;
	parts._objects = _objects.get();
	parts._funds = &_funds;
	parts._year = _year.get();
	parts._office = _office.get();
	parts._state = &_state;
	parts._scenario = _scenario.get();
	parts._records = _records.get();
	parts._deals = _deals.get();
	parts._end = _end.get();
	parts._events = &_events;
	parts._misc = &_misc;
	_model.reset(new GameModel(parts, &_modelHost));

	Selection::Env selectionEnv;

	selectionEnv._view = &_view;
	selectionEnv._grid = &_grid;
	selectionEnv._state = &_state;
	selectionEnv._table = &_table;
	selectionEnv._math = &_math;
	selectionEnv._status = &_status;
	selectionEnv._effectText = _resources->getText("txt_poa_eff");
	_selection.reset(new Selection(selectionEnv));

	MapQuery::Env queryEnv;

	queryEnv._view = &_view;
	queryEnv._flags = &_flags;
	queryEnv._objects = _objects.get();
	queryEnv._grid = &_grid;
	queryEnv._state = &_state;
	queryEnv._table = &_table;
	queryEnv._labelFont = _resources->getFont(2);
	queryEnv._textWidth = textWidth;
	_query.reset(new MapQuery(queryEnv));
	_cursor.reset(new CellCursor(&_view, &_flags, &_grid, _host));
	_view.addObserver(_cursor.get());
	_flags.addObserver(_cursor.get());

	if (!_book.load(*_resources))
		warning("AniGames: book.ini did not load");

	return startNew(_mode);
}

// Game_startNew (4219D0) and the loads of Game_initNew in the order of Game_resetForLoad (4213B0)
bool LeoGame::startNew(int difficulty) {
	_mode = difficulty;
	_table.load(_dealsCod);
	_equipment.load(_equipCod, _mode);
	_math.load(_mathCod);
	_misc.load(_scenarioCod);
	_deals->load(_dealsCod);
	_deals->reset();
	_records->load(_fundsCod);
	_records->reset();
	_clock->reset();

	if (!_grid.reinit(_maps))
		return false;

	_leo.reset(_grid);
	_objects->load(_geo);
	_selection->clear();
	_funds.loadInitial(_finance, _mode);
	_year->reset();
	_office->load(_officeCod, _mode);
	_state.reset();
	_events.clear();
	_cursor->update();
	_scenario->load(_scenarioCod);
	_end->reset();

	return true;
}

void LeoGame::ModelHost::savePart(Part part, Common::WriteStream &stream) {
	switch (part) {
	case kSelection:
		_game->_selection->save(stream);
		break;

	case kMapView:
		_game->_view.save(stream);
		break;

	case kMapState:
		_game->_flags.save(stream);
		break;
	}
}

void LeoGame::ModelHost::loadPart(Part part, Common::ReadStream &stream) {
	switch (part) {
	case kSelection:
		_game->_selection->load(stream);
		break;

	case kMapView:
		_game->_view.load(stream);
		break;

	case kMapState:
		_game->_flags.load(stream);
		break;
	}
}

} // End of namespace AniGames

} // End of namespace NGI

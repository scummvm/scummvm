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

#include "ngi/adv/anigames/inifile.h"
#include "ngi/adv/anigames/ui/mapscreen.h"
#include "ngi/adv/anigames/ui/text.h"
#include "ngi/adv/anigames/ui/ui.h"

namespace NGI {

namespace AniGames {

namespace {

// the colour of the text of a button by its state (dword_46D91C)
const uint kTextColors[3] = { 20865, 20865, 16904 };

MapContext &map() {
	return *ui()->map();
}

}

// TtButtonTwoText_ctor (4167F0)
TtButtonTwoText::TtButtonTwoText(Control *parent, const Area &area, const char *tooltipKey) : Button(parent, area, tooltipKey, nullptr) {
	_font = ui()->resources().getFont(1);
}

// TtButtonTwoText_draw (416AA0)
void TtButtonTwoText::paint() {
	Screen &screen = ui()->screen();
	const int shift = _pressed ? 2 : 0;

	Button::paint();

	_font->_info._color = kTextColors[state()];
	screen.text(_font, _first.c_str(), _offsetX - screen.textWidth(_font, _first.c_str()) + _area._right - 32 + shift, _offsetY + _area._top + 17 + shift);
	_font->_info._color = kTextColors[state()];
	screen.text(_font, _second.c_str(), _offsetX - screen.textWidth(_font, _second.c_str()) + _area._right - 32 + shift, _offsetY + _area._top + 31 + shift);
}

// TtButton_thunkUpdate (416B80)
void TtButtonTwoText::update() {
	if (map()._state->_running)
		disable();
	else
		enable();

	refreshText();
}

// TtDeals1_ctor (41A670)
TtDeals1::TtDeals1(Control *parent) : TtButtonTwoText(parent, Area(67, 260, 210, 316), "tt_deals1") {
	map()._leo->addObserver(this);
	_offsetX = -1;
	_offsetY = 0;
	_first = Common::String::format("%d", (int)(map()._leo->total() + 0.5));
	_second = ui()->resources().getText("txt_n_leo");
	_dirty = true;
}

// TtDeals1_refreshText (41A870)
void TtDeals1::refreshText() {
	_first = Common::String::format("%d", (int)(map()._leo->total() + 0.5));
	_second = ui()->resources().getText("txt_n_leo");
	_dirty = true;
}

// TtDeals2_ctor (416BE0)
TtDeals2::TtDeals2(Control *parent) : TtButtonTwoText(parent, Area(67, 320, 210, 376), "tt_deals2") {
	map()._funds->addObserver(this);
	_offsetX = 4;
	_offsetY = -2;
	_first = formatGrouped(map()._funds->get(Funds::kCommon));
	_second = "$";
	_dirty = true;
}

// TtDeals2_refreshText (416E30)
void TtDeals2::refreshText() {
	_first = formatGrouped(map()._funds->get(Funds::kCommon));
	_second = "$";
	_dirty = true;
}

// TtDeals3_ctor (41C340)
TtDeals3::TtDeals3(Control *parent) : TtButtonTwoText(parent, Area(67, 200, 210, 256), "tt_deals3") {
	map()._funds->addObserver(this);
	_offsetX = 4;
	_offsetY = 3;
	_first = formatGrouped(map()._funds->get(Funds::kMembers));
	_second = ui()->resources().getText("txt_n_mem");
	_dirty = true;
}

// TtDeals3_refreshText (41C540)
void TtDeals3::refreshText() {
	_first = formatGrouped(map()._funds->get(Funds::kMembers));
	_second = ui()->resources().getText("txt_n_mem");
	_dirty = true;
}

// TtPlain_ctor (41CDB0)
TtPlain::TtPlain(Control *parent, const Area &area, const char *tooltipKey) : Button(parent, area, tooltipKey, nullptr) {
	map()._state->addObserver(this);
}

// TtPlain_thunkUpdate (41CEE0)
void TtPlain::onScenarioChanged(const ScenarioState *state) {
	if (state->_running)
		disable();
	else
		enable();
}

// TtMapBack_ctor (416580)
TtMapBack::TtMapBack(Control *parent) : Button(parent, Area(320, 726, 361, 767), "tt_map_back", nullptr) {
	map()._state->addObserver(this);
	disable();
	setPicture(18, 42);
}

// TtMapBack_thunkUpdate (4166F0)
void TtMapBack::onScenarioChanged(const ScenarioState *state) {
	if (!state->_running)
		disable();
	else if (state->_id < 32)
		enable();
}

// ThunkTo42D080 (416740)
void TtMapBack::onClick() {
	map()._host->selectGoal(map()._state->_id);
}

// MapScreenButtons_ctor (41AB70)
MapScreenButtons::MapScreenButtons(Control *parent) : Widget(parent, Area(0, 0, 379, 768), nullptr, nullptr, false) {
	_picture = ui()->resources().getImage(3);

	Button *member = new Button(this, Area(9, 200, 65, 256), "tt_be_member", nullptr);

	member->setPicture(11, 57);

	TtPlain *office = new TtPlain(this, Area(9, 260, 65, 316), "tt_office1");

	office->setPicture(13, 57);

	TtPlain *office2 = new TtPlain(this, Area(9, 320, 65, 376), "tt_office2");

	office2->setPicture(15, 57);

	TtDeals3 *members = new TtDeals3(this);

	members->setPicture(12, 57);

	TtDeals1 *leopards = new TtDeals1(this);

	leopards->setPicture(14, 57);

	TtDeals2 *money = new TtDeals2(this);

	money->setPicture(16, 57);
	new TtMapBack(this);
}

// MapScreenButtons_draw (41AF10)
void MapScreenButtons::paint() {
	ui()->screen().putPicture(_picture);
	Control::paint();
}

// MapScreenButtons_onButton (41AF30)
void MapScreenButtons::onCommand(Control *child, int code) {
	MapContext &m = map();

	switch (child->index()) {
	case 0:
		m._host->openUrl(m._ini->getString("urls", "be_member"));
		break;

	case 1:
		ui()->app().host()->startClient(1);
		break;

	case 2:
		ui()->app().host()->startClient(2);
		break;

	case 3:
		m._host->showScreen(MapHost::kFeedback);
		break;

	case 4:
		m._host->showScreen(MapHost::kGoals);
		break;

	case 5:
		m._host->selectGoal(34);
		break;

	default:
		break;
	}
}

// TtStats_ctor (41E250)
TtStats::TtStats(Control *parent) : Button(parent, Area(211, 518, 259, 566), "tt_stats", nullptr) {
	setPicture(17, 49);
}

// TtStats_draw (41E320)
void TtStats::paint() {
	ui()->screen().pushClipRect(211, 518, 259, 566);
	Button::paint();
	ui()->screen().popClipRect();
}

// TtStats_onClick (41E360)
void TtStats::onClick() {
	map()._host->showScreen(MapHost::kStats);
}

// TtSurvey_ctor (416FF0)
TtSurvey::TtSurvey(Control *parent) : Control(parent, Area(237, 14, 353, 95)) {
	_picture = ui()->resources().getImage(136);
	_font = ui()->resources().getFont(1);
}

// TtSurvey_pickState (417240)
bool TtSurvey::pickState() {
	const uint32 flags = map()._flags->flags();

	if (!(flags & ViewFlags::kDealLayers))
		return false;

	if (flags & 0x100)
		_frame = 0;
	else if (flags & 0x1000)
		_frame = 6;
	else if (flags & 0x2000)
		_frame = 1;
	else if (flags & 0x4000)
		_frame = 5;
	else if (flags & 0x8000)
		_frame = 2;
	else if (flags & 0x20000)
		_frame = 3;
	else if (flags & 0x40000)
		_frame = 4;

	return true;
}

// TtSurvey_draw (417160)
void TtSurvey::paint() {
	Screen &screen = ui()->screen();

	if (pickState()) {
		screen.rectangle(16769471, 237, 14, 352, 17);
		screen.rectangle(16769471, 237, 91, 352, 94);
		screen.rectangle(16769471, 237, 17, 239, 91);
		screen.rectangle(16769471, 349, 17, 352, 91);
		_picture->setOriginX(240);
		screen.pushClipY(17, _frameHeight + 17 - 1);
		_picture->setOriginY(17 - _frame * _frameHeight);
		screen.putPicture(_picture);
		screen.popClipY();
	}

	Control::paint();
}

// LegendPanel_ctor (4193D0)
LegendPanel::LegendPanel(Control *parent) : Control(parent, Area(602, 609, 890, 705)) {
	for (int i = 0; i < 10; i++)
		_colors[i] = 0;

	map()._flags->addObserver(this);
	map()._grid->addObserver(this);
	_left = ui()->resources().getImage(52);
	_right = ui()->resources().getImage(53);
	_font = ui()->resources().getFont(1);
	update();
}

// LegendPanel_update (419980)
void LegendPanel::update() {
	const uint32 flags = map()._flags->flags();

	if (!(flags & 0x1F)) {
		hide();

		return;
	}

	show();

	static const char *const kKeys[5] = { "dt_leg_leo", "dt_leg_musk", "dt_leg_roe", "dt_leg_deer", "dt_leg_poach" };

	if (flags & 1)
		_species = 0;
	else if (flags & 2)
		_species = 1;
	else if (flags & 4)
		_species = 2;
	else if (flags & 8)
		_species = 3;
	else
		_species = 4;

	setText(ui()->resources().getText(kKeys[_species]).c_str());

	const float *low = MapPainter::heatLow(_species);
	const float *high = MapPainter::heatHigh(_species);

	for (int i = 0; i < 10; i++) {
		const double t = (double)i * 0.1;
		const int r = (int)((1.0 - t) * low[0] + t * high[0]);
		const int g = (int)((1.0 - t) * low[1] + t * high[1]);
		const int b = (int)((1.0 - t) * low[2] + t * high[2]);

		_colors[i] = (r << 16) | (g << 8) | b;
	}

	int top = (int)(map()._math->_densityScale * MapPainter::heatPeak(ui()->map(), _species) + 0.5);

	if (!top)
		top = 1;

	_maximum = Common::String::format("%d", top);
}

// LegendPanel_draw (4196B0)
void LegendPanel::paint() {
	Screen &screen = ui()->screen();

	screen.line(0, 0xFFFFFFFF, 631, 609, 861, 609);
	screen.line(0, 0xFFFFFFFF, 631, 637, 861, 637);
	screen.line(0, 0xFFFFFFFF, 603, 705, 889, 705);
	screen.line(0, 0xFFFFFFFF, 602, 638, 602, 705);
	screen.line(0, 0xFFFFFFFF, 890, 638, 890, 705);
	screen.rectangle(14801569, 631, 610, 861, 636);
	screen.rectangle(15657417, 603, 638, 889, _area._bottom - 1);
	_left->setOrigin(602, 609);
	screen.putPicture(_left);
	_right->setOrigin(862, 609);
	screen.putPicture(_right);
	screen.rectangle(0, 848, 655, 872, 677);

	const int width = screen.textWidth(_font, _text.c_str());

	_font->_info._color = 41730;
	screen.text(_font, _text.c_str(), (1492 - width) / 2 + 1, (1247 - _font->_info._height) / 2 + 1);
	screen.line(0, 0xFFFFFFFF, 621, 650, 621, 682);
	screen.line(0, 0xFFFFFFFF, 848, 650, 848, 682);
	screen.line(0, 0xFFFFFFFF, 621, 655, 848, 655);
	screen.line(0, 0xFFFFFFFF, 621, 677, 848, 677);

	for (int i = 0, k = 0; k < 2250; i++, k += 225)
		screen.rectangle(_colors[i], k / 10 + 622, 656, (k + 225) / 10 + 622, 676);

	_font->_info._color = 0;
	screen.text(_font, "0", 622 - screen.textWidth(_font, "0") / 2, 686);
	_font->_info._color = 0;
	screen.text(_font, _maximum.c_str(), 847 - screen.textWidth(_font, _maximum.c_str()) / 2, 686);
	Control::paint();
}

// CalendarPanel_ctor (419F60)
CalendarPanel::CalendarPanel(Control *parent) : Widget(parent, Area(28, 534, 247, 691), nullptr, nullptr, false) {
	map()._clock->addListener(this);
	_seasons = ui()->resources().getImage(5);
	_months = ui()->resources().getImage(6);
	_frame = ui()->resources().getImage(7);
	_seasons->setOrigin(28, 642);
	_months->setOrigin(28, 642);
	_frame->setOrigin(28, 534);
	_font = ui()->resources().getFont(0);
}

// CalendarPanel_onMouse (41A5C0)
void CalendarPanel::onClockEvent(GameClock *clock, int events) {
	if (events & GameClock::kDay)
		_dirty = true;
}

// CalendarPanel_draw (41A1F0)
void CalendarPanel::paint() {
	// the table at 46DCE8: the columns of the seasons on the picture of the months
	static const int kSeasons[8] = { 115, 170, 223, 281, 328, 386, 427, 484 };
	Screen &screen = ui()->screen();
	MapContext &m = map();
	const GameClock &clock = *m._clock;

	_seasons->setOriginX(-185 - 420 * (clock.dayOfYear() + 1) / 365);

	const int end = _seasons->width() + _seasons->originX();

	if (end <= 28)
		_seasons->setOriginX(end);

	_months->setOriginX(_seasons->originX());
	screen.pushClipRect(28, 534, 247, 691);
	screen.rectangle(120, 30, 535, 210, 628);

	int previous = 0;

	for (int i = 0, index = 0; ; i++, index += 1096) {
		if (index / 176 > clock.decade())
			break;

		const int x = 31 + i;
		const double y = 608.0 - 64.0 / m._misc->_leoSuccess * m._year->getRecord(index / 176)._leopards;

		if (x > 207)
			break;

		if (i <= 0 || abs((int)y - previous) <= 2)
			screen.pixel(6610096, x, (int)y);
		else
			screen.line(6610096, 0xFFFFFFFF, x, previous, x, (int)y);

		previous = (int)y;

		if (i + 1 >= 176)
			break;
	}

	screen.line(6604976, 0x55555555, 31, 608, 207, 608);

	const int column = 142 - _months->originX();
	int split = 142;

	for (int k = 0; k < 8; k++) {
		if (column >= kSeasons[k] && column <= kSeasons[k] + 27) {
			split = kSeasons[k] - column + 170;
			break;
		}
	}

	screen.setClipRect(28, 534, split, 691);

	Picture *strips[2] = { _months, _seasons };

	for (int pass = 0; pass < 2; pass++) {
		Picture *strip = strips[pass];
		const int width = strip->width();
		const int origin = strip->originX();

		for (int x = origin; x + width >= 28 && x <= 247; x += width) {
			strip->setOriginX(x);
			screen.putPicture(strip);
		}

		strip->setOriginX(origin);

		if (pass == 0)
			screen.setClipRect(split, 534, 247, 691);
	}

	screen.setClipRect(28, 534, 247, 691);
	screen.putPicture(_frame);

	if (clock.year() >= 30) {
		screen.rectangle(12254976, 30, 633, 206, 636);
	} else {
		const int done = 176 * (clock.totalDays() + 1) / 10950;

		if (176 - done > 0)
			screen.rectangle(0, done + 30, 633, 206, 636);

		if (done > 0)
			screen.rectangle(12254976, 30, 633, done + 30, 636);
	}

	_font->_info._color = 52827;
	screen.text(_font, clock.dateText().c_str(), 34, 612);
	screen.popClipRect();
	Control::paint();
}

// SpeedRuler_ctor (41E6E0)
SpeedRuler::SpeedRuler(Control *parent) : Widget(parent, Area(293, 684, 312, 750), "tt_tsruler", nullptr, false) {
	_speed = map()._clock->speed();
	map()._clock->addListener(this);
	_background = ui()->resources().getImage(9);
	_knob = ui()->resources().getImage(10);
	_background->setOrigin(293, 684);
}

// SpeedRuler_draw (41E900)
void SpeedRuler::paint() {
	// the table at 46E230: the row of the knob for the speeds 0 to 4
	static const int kRows[5] = { 729, 719, 709, 699, 689 };
	Screen &screen = ui()->screen();
	const int y = kRows[_speed];

	screen.pushClipRect(293, 684, 312, 750);
	screen.putPicture(_background);
	_knob->setOriginX(293);
	screen.pushClipY(y, 18 + y - 1);
	_knob->setOriginY(y - 18 * (_speed > 0));
	screen.putPicture(_knob);
	screen.popClipY();
	Control::paint();
	screen.popClipRect();
}

int SpeedRuler::speedAt(int y) {
	return (743 - CLIP(y, 698, 738)) / 10;
}

// SpeedRuler_onMouseDown (41E9A0)
bool SpeedRuler::onLeftDown(const MouseEvent &event) {
	if (!hitTest(event._x, event._y))
		return false;

	ui()->dispatcher().setCapture(this);

	const int speed = speedAt(event._y);

	if (_speed != speed) {
		_speed = speed;
		_dirty = true;
		map()._clock->setSpeed(speed);
		ui()->playSound(16, true);
	}

	return true;
}

// SpeedRuler_onMouseUp (41EA50)
bool SpeedRuler::onLeftUp(const MouseEvent &event) {
	if (event._capture != static_cast<InputListener *>(this))
		return false;

	ui()->dispatcher().setCapture(nullptr);

	const int speed = speedAt(event._y);

	if (_speed != speed) {
		_speed = speed;
		_dirty = true;
		map()._clock->setSpeed(speed);
	}

	return true;
}

// SpeedRuler_onMouseMove (41EAE0)
bool SpeedRuler::onMouseMove(const MouseEvent &event) {
	if (event._capture != static_cast<InputListener *>(this))
		return Widget::onMouseMove(event);

	const int speed = speedAt(event._y);

	if (_speed != speed) {
		_speed = speed;
		_dirty = true;
		map()._clock->setSpeed(speed);
		ui()->playSound(16, true);
	}

	return true;
}

// SpeedRuler_onClockEvent (41EB70)
void SpeedRuler::onClockEvent(GameClock *clock, int events) {
	if (!(events & GameClock::kSpeed))
		return;

	const int speed = clock->speed();

	if (_speed != speed) {
		_speed = speed;
		_dirty = true;
		clock->setSpeed(speed);
	}
}

// StatusBar_ctor (41E420)
StatusBar::StatusBar(Control *parent) : Control(parent, Area(381, 725, 889, 767)) {
	map()._status->addObserver(this);
	_font = ui()->resources().getFont(1);
}

// StatusBar_draw (41E5C0)
void StatusBar::paint() {
	Screen &screen = ui()->screen();

	screen.rectangle(0, 381, 725, 889, 767);
	screen.setScan(true);
	_font->_info._color = 50712;
	drawLines(screen, _font, 383, 0, 733, _font->_info._height + 6, map()._status->lines());
	screen.setScan(false);
	Control::paint();
}

// ZoomToggle_ctor (41EBE0)
ZoomToggle::ZoomToggle(Control *parent) : Button(parent, Area(155, 149, 196, 185), "tt_zoom", nullptr), _hit(154, 147, 184, 177) {
	setPicture(8, 40);
}

// ZoomToggle_hitTest (41ECD0)
bool ZoomToggle::hitTest(int x, int y) const {
	return _hit.contains(x, y);
}

// ZoomToggle_getPictureIndex (41ED00)
int ZoomToggle::state() const {
	return !map()._flags->overview() + (_pressed ? 2 : 0);
}

// ZoomToggle_onClick (41ED40)
void ZoomToggle::onClick() {
	map()._flags->toggle(ViewFlags::kOverview);
}

} // End of namespace AniGames

} // End of namespace NGI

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


#include "common/debug.h"
#include "common/str.h"
#include "common/system.h"

#include "graphics/managed_surface.h"

#include "ngi/determinism.h"
#include "ngi/ngi.h"
#include "ngi/ngi32.h"
#include "ngi/debugger/dt-internal.h"
#include "ngi/adv/anigames/app.h"
#include "ngi/adv/anigames/inifile.h"
#include "ngi/adv/anigames/resources.h"
#include "ngi/adv/anigames/ui/bars.h"
#include "ngi/adv/anigames/ui/box.h"
#include "ngi/adv/anigames/ui/button.h"
#include "ngi/adv/anigames/ui/dialog.h"
#include "ngi/adv/anigames/ui/label.h"
#include "ngi/adv/anigames/ui/list.h"
#include "ngi/adv/anigames/ui/tabbar.h"
#include "ngi/adv/anigames/ui/textinput.h"
#include "ngi/adv/anigames/ui/tooltip.h"
#include "ngi/adv/anigames/ui/ui.h"

namespace NGI {
namespace DT {

namespace {

using namespace AniGames;

struct Counter {
	uint _done = 0;
	uint _failed = 0;
};

void check(Counter &count, bool ok, const char *what) {
	count._done++;

	if (!ok) {
		count._failed++;
		debug("DT agwidgets FAILED %s", what);
	}
}

// the calls of the widgets as lines of the log
class LogTrace : public Screen::Trace {
public:
	const char *_case = "";

	void line(const Common::String &text) override {
		debug("DT agwidgets %s %s", _case, text.c_str());
	}
};

class TestHost : public AppHost {
public:
	Common::Array<int> _sounds;

	void playSound(int id, bool restart) override { _sounds.push_back(id); }
};

// a parent that remembers what its children report
class Parent : public Control {
public:
	Parent() : Control(nullptr, Area(0, 0, 1024, 768)) {}

	Common::Array<Common::String> _commands;

	void onCommand(Control *child, int code) override {
		_commands.push_back(Common::String::format("%d:%d", child->index(), code));
	}
};

class TestDialog : public Dialog {
public:
	TestDialog(const Area &area, const char *textKey, int style) : Dialog(area, textKey, style) {}

	Common::String _log;

	void onClose() override { _log += "close "; }
	void onAccepted() override { _log += "ok "; }
	void onCanceled() override { _log += "cancel "; }
};

struct Fixture {
	Resources _res;
	IniFile _ini;
	TestHost _host;
	App _app;
	Screen _screen;
	LogTrace _trace;
	Ui _ui;
	Ui *_old;

	Fixture() : _app(&_res, &_host), _screen(&g_ngi->_backgroundSurface), _ui(&_app, &_res, &_screen), _old(ui()) {
		_ini.load("Leo.ini");
		_res.loadFolders(_ini);
		_app.timer().setManual(true);
		_app.timer().advanceManual(1000);
		_app.timer().update();
		_screen.setTrace(&_trace);
		setUi(&_ui);
	}

	~Fixture() {
		setUi(_old);
	}

	// a case: the screen is cleared, the parameters go to the log
	void begin(const char *name, const Common::String &params) {
		_trace._case = name;
		g_ngi->_backgroundSurface.fillRect(Common::Rect(0, 0, 1024, 768), 0x7BEF);
		g_ngi->presentRect(0, 0, 1024, 768);
		debug("DT agwidgets %s case %s", name, params.c_str());
	}

	void end() {
		_screen.present();
		g_system->updateScreen();
		testShotNow();
	}

	void send(uint message, int x, int y, int wParam = 0) {
		_app.dispatcher().handleMessage(message, wParam, (x & 0xFFFF) | (y << 16));
	}

	void key(int code) {
		_app.dispatcher().handleMessage(kKeyDown, code, 1);
	}

	void character(int code) {
		_app.dispatcher().handleMessage(kChar, code, 1);
	}

	void tick(uint64 ticks) {
		_app.timer().advanceManual(ticks);
		_app.timer().update();
	}

	void paint(Control &control) {
		control.setDirty(true);
		control.tick();
	}
};

Common::String oneLine(const Common::String &text) {
	Common::String result = text;

	for (uint i = 0; i < result.size(); i++) {
		if (result[i] == '\n')
			result.setChar('|', i);
	}

	return result;
}

Common::String rectText(const Area &area) {
	return Common::String::format("%d %d %d %d", area._left, area._top, area._right, area._bottom);
}

// the sizes of the fonts and pictures, as lines of the log
void testSizes(Fixture &f) {
	for (int id = 0; id < 5; id++) {
		FontData *font = f._res.getFont(id);

		if (font)
			debug("DT agwidgets font %d %d %d", id, font->_info._height, font->_info._spacing);
	}

	const int images[] = {26, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48};

	for (uint i = 0; i < ARRAYSIZE(images); i++) {
		Picture *picture = f._res.getImage(images[i]);

		if (picture)
			debug("DT agwidgets pic %d %d %d", images[i], picture->width(), picture->height());
	}
}

// Tooltip_layout (40E410) and Tooltip_paint (40E4F0): the tip of a widget under the pointer
void testTooltip(Fixture &f, Counter &count) {
	Parent root;
	Widget widget(&root, Area(300, 300, 400, 330), "tt_ok", nullptr, false);

	check(count, !widget.tooltipText().empty(), "tt_ok is a text");

	const int places[3][2] = {{320, 310}, {1000, 740}, {500, 700}};

	for (int i = 0; i < 3; i++) {
		Tooltip *tip = f._ui.tooltip();

		tip->setTarget(nullptr);
		tip->hide();
		widget.move(places[i][0] - 10, places[i][1] - 5);
		widget.resize(100, 30);
		f.begin("tooltip", Common::String::format("%d %d %d %s", places[i][0], places[i][1], i, oneLine(widget.tooltipText()).c_str()));
		f.send(kMouseMove, places[i][0], places[i][1]);
		check(count, tip->target() == &widget, "the widget is the target");
		tip->tick();
		check(count, !tip->visible(), "the tip waits for the delay");
		f.tick(400);
		tip->tick();
		check(count, !tip->visible(), "0.4 s is not enough");
		f.tick(200);
		tip->tick();
		check(count, tip->visible(), "0.6 s shows the tip");
		f.end();
	}

	// a message that is not a mouse move drops the target (Dispatcher_handleMessage 410EE0)
	f.key(65);
	check(count, f._ui.tooltip()->target() == nullptr && !f._ui.tooltip()->visible(), "a key drops the tip");
}

// Label_paint (40E050)
void testLabel(Fixture &f, Counter &count) {
	Parent root;

	f.begin("label", "3");

	for (int align = 0; align < 3; align++) {
		Label label(&root, "Hello");

		label.move(20, 20 + 40 * align);
		label.resize(300, 30);
		label.setAlign(static_cast<Label::Align>(align));
		label.setColor(0xF800 >> align);
		debug("DT agwidgets label item %d 20 %d 320 %d %x", align, 20 + 40 * align, 50 + 40 * align, 0xF800 >> align);
		f.paint(label);
	}

	f.end();
	check(count, root.childCount() == 0, "the labels removed themselves");
}

// FramedButton_paint (40A6E0), ImageButton_slot20 (4097F0): the text, three states
void testButtons(Fixture &f, Counter &count) {
	Parent root;

	f.begin("button", "3");

	for (int state = 0; state < 3; state++) {
		ImageButton button(&root, Area(20 + 140 * state, 20, 150 + 140 * state, 50), nullptr, nullptr);

		button.setText("Ok");

		if (state == 1) {
			f.send(kLeftDown, 40 + 140 * state, 30);
			check(count, button.pressed() && button.state() == Button::kPressed, "the button goes down");
		} else if (state == 2) {
			button.disable();
			check(count, button.state() == Button::kDisabled, "a disabled button");
		}

		debug("DT agwidgets button item %d %d", state, 20 + 140 * state);
		f.paint(button);

		if (state == 1) {
			f.send(kLeftUp, 40 + 140 * state, 30);
			check(count, !button.pressed() && root._commands.size() == 1 && root._commands[0] == "0:0", "the click reaches the parent");
		}
	}

	f.end();

	// a button of a picture strip: the frame is cut by the clip (Button_paint 408510)
	f.begin("picbutton", "3");

	for (int state = 0; state < 3; state++) {
		ImageButton button(&root, Area(), nullptr, nullptr);

		button.setPicture(33, 26);
		button.move(20 + 60 * state, 100);
		button.resize(30, 30);

		if (state == 1)
			f.send(kLeftDown, 30 + 60 * state, 110);
		else if (state == 2)
			button.disable();

		debug("DT agwidgets picbutton item %d %d", state, 20 + 60 * state);
		f.paint(button);

		if (state == 1)
			f.send(kLeftUp, 30 + 60 * state, 110);
	}

	f.end();
	check(count, f._host._sounds.size() == 2 && f._host._sounds[0] == 16, "the press plays the sound 16");
}

// CheckBox_paint (409A10), ToggleButton
void testCheckBox(Fixture &f, Counter &count) {
	Parent root;

	f.begin("checkbox", "4");

	for (int i = 0; i < 4; i++) {
		CheckBox box(&root, Area(20, 20 + 30 * i, 0, 0), nullptr, nullptr);

		box.setText("Option");

		if (i == 1) {
			f.send(kLeftDown, 25, 25 + 30);
			f.send(kLeftUp, 25, 25 + 30);
			check(count, box.on(), "a click toggles the box");
		} else if (i == 2) {
			box.setState(true);
			f.send(kLeftDown, 25, 25 + 60);
		} else if (i == 3) {
			box.setState(true);
			box.disable();
		}

		debug("DT agwidgets checkbox item %d 20 %d %d %d", i, 20 + 30 * i, i == 3 ? 2 : (i == 1 ? 1 : 0), i == 0 ? 0 : 1);
		f.paint(box);

		if (i == 2)
			f.send(kLeftUp, 600, 600);
	}

	f.end();
}

// TextInput: the three states, the caret, the keys
void testTextInput(Fixture &f, Counter &count) {
	Parent root;

	f.begin("textinput", "3");

	TextInput first(&root, Area(20, 20, 220, 0), nullptr, nullptr);
	TextInput second(&root, Area(20, 70, 220, 0), nullptr, nullptr);
	TextInput third(&root, Area(20, 120, 220, 0), nullptr, nullptr);

	first.setText("plain");
	second.setText("editing");
	third.setText("off");
	third.setAlign(2);
	third.disable();
	second.setAlign(1);

	f.send(kLeftDown, 50, 85);
	check(count, second.editing() && second.caretPos() == 7, "a click begins the edit at the end");
	f.character('a');
	f.character('-');
	f.character('#');
	check(count, second.text() == "editinga-", "a letter and a minus are taken, a hash is not");
	f.key(8);
	check(count, second.text() == "editinga" && second.caretPos() == 8, "backspace");
	f.key(0x25);
	f.key(0x25);
	f.key(0x2E);
	check(count, second.text() == "editina" && second.caretPos() == 6, "delete behind the caret");
	f.key(0x24);
	f.character('x');
	check(count, second.text() == "xeditina" && second.caretPos() == 1, "home and a letter");
	f.key(0x23);
	check(count, second.caretPos() == 8, "end");

	debug("DT agwidgets textinput item 0 20 20 220 50 plain 0 1");
	debug("DT agwidgets textinput item 1 20 70 220 100 xeditina 1 8");
	debug("DT agwidgets textinput item 2 20 120 220 150 off 2 0");
	f.paint(first);
	f.paint(second);
	f.paint(third);

	// the caret blinks every half second while it is edited
	second.tick();
	f.tick(600);
	second.tick();
	f.paint(second);
	f.end();

	f.key(13);
	check(count, !second.editing() && root._commands.size() == 1 && root._commands[0] == "1:1", "enter ends the edit with the code 1");
	f.send(kLeftDown, 50, 85);
	f.key(27);
	check(count, !second.editing() && root._commands.size() == 2 && root._commands[1] == "1:0", "escape ends the edit with the code 0");

	TextInput numeric(&root, Area(20, 200, 220, 0), nullptr, nullptr);

	numeric.setNumeric(true);
	numeric.setMaxLength(3);
	numeric.beginEdit();
	f.character('1');
	f.character('x');
	f.character('2');
	f.character(' ');
	f.character('3');
	f.character('4');
	check(count, numeric.text() == "123", "a numeric input takes three digits");
	f.send(kLeftDown, 900, 700);
	check(count, !numeric.editing(), "a click outside ends the edit");
}

// ProgressBar_paint (40AD90), the sliders
void testBars(Fixture &f, Counter &count) {
	Parent root;

	f.begin("progress", "3");

	for (int i = 0; i < 3; i++) {
		ProgressBar bar(&root, Area(20, 20 + 40 * i, 220, 50 + 40 * i), nullptr);

		bar.setRange(0, 200);
		bar.setValue(i == 0 ? 0 : (i == 1 ? 100 : 300));

		if (i == 1)
			bar.setText("half");

		debug("DT agwidgets progress item %d 20 %d 220 %d 0 200 %d %s", i, 20 + 40 * i, 50 + 40 * i, i == 0 ? 0 : (i == 1 ? 100 : 300), i == 1 ? "half" : "-");
		f.paint(bar);
	}

	f.end();

	f.begin("vslider", "3");

	for (int i = 0; i < 3; i++) {
		VSlider slider(&root, Area(20 + 40 * i, 20, 0, 300), nullptr);

		slider.setRange(0, 10);
		slider.setStep(1);

		if (i == 1) {
			f.send(kLeftDown, 25 + 40, 20);
			check(count, slider.value() == 0, "the top of a vertical slider");
			f.send(kMouseMove, 25 + 40, 300);
			check(count, slider.value() == 10, "the bottom of a vertical slider");
			f.send(kMouseMove, 25 + 40, 160);
			check(count, slider.value() == 5, "the middle of a vertical slider");
			f.send(kLeftUp, 25 + 40, 160);
			check(count, f._app.dispatcher().capture() == nullptr, "the slider lets the capture go");
			check(count, root._commands.size() >= 2, "the parent hears the values");
		} else if (i == 2) {
			slider.setValue(10);
		}

		debug("DT agwidgets vslider item %d %d 20 %d 300 0 10 %d", i, 20 + 40 * i, 42 + 40 * i, slider.value());
		f.paint(slider);
	}

	f.end();

	f.begin("hslider", "3");

	for (int i = 0; i < 3; i++) {
		HSlider slider(&root, Area(20, 20 + 70 * i, 320, 0), nullptr);

		slider.setRange(0, 100);

		if (i == 1) {
			f.send(kLeftDown, 170, 20 + 70 + 20);
			check(count, slider.value() > 0 && slider.value() < 100, "a click in the middle of a horizontal slider");
			f.send(kLeftUp, 170, 90);
		} else if (i == 2) {
			f.send(kLeftDown, 300, 20 + 140 + 20);
			check(count, slider.value() == 100 || slider.value() > 90, "a click far right");
			f.send(kLeftUp, 300, 160);
		}

		debug("DT agwidgets hslider item %d 20 %d 320 0 100 %d", i, 20 + 70 * i, slider.value());
		f.paint(slider);
	}

	f.end();
}

// TextBox, BevelBox, the wrap of the text (Text_wrap 414F80)
void testBoxes(Fixture &f, Counter &count) {
	Parent root;

	f.begin("textbox", "4");

	BevelBox bevel(&root, Area(20, 20, 300, 60));

	bevel.setText("Bevel");
	debug("DT agwidgets textbox item 0 20 20 300 60 Bevel 0 1 0");
	f.paint(bevel);

	TextBox centered(&root, Area(20, 80, 300, 120), nullptr);

	centered.setAlign(2);
	centered.setVCenter(true);
	centered.setShadow(true, 0x1F);
	centered.setText("Centered");
	debug("DT agwidgets textbox item 1 20 80 300 120 Centered 2 0 1");
	f.paint(centered);

	TextBox wrapped(&root, Area(20, 140, 220, 300), nullptr);

	wrapped.setMultiline(true);
	wrapped.setPadding(4, 2, 4, 0);
	wrapped.setBackground(true, 0xFFEBBF);
	wrapped.setText("A text that wraps\nsecond  paragraph with some words to fill the box");
	check(count, wrapped.text().empty() && wrapped.lines().size() >= 3, "the lines replace the text");
	debug("DT agwidgets textbox item 2 20 140 220 300 wrap 0 0 0 %u", wrapped.lines().size());
	f.paint(wrapped);

	for (uint i = 0; i < wrapped.lines().size(); i++)
		debug("DT agwidgets textbox line %u %s", i, oneLine(wrapped.lines()[i]).c_str());

	f.end();
}

// ScrollList, StripedList, ItemList: the rows, the selection, the keys
void testLists(Fixture &f, Counter &count) {
	Parent root;

	f.begin("stripedlist", "7");

	StripedList list(&root, Area(20, 20, 220, 170), nullptr);

	list.setKeys(true);
	list.setWheel(true);

	for (int i = 0; i < 8; i++)
		new Label(&list, Common::String::format("Row %d", i).c_str());

	check(count, list.childCount() == 8, "eight rows");
	list.setRowSize(30);
	check(count, list.visibleCount() == 5, "five rows are shown");

	f.send(kLeftDown, 100, 20 + 30 * 2 + 5);
	check(count, list.selected() == 2 && root._commands.size() == 1 && root._commands[0] == "0:2", "a click selects the row 2");
	list.select(7);
	check(count, list.selected() == 7 && list.top() == 3, "the last row scrolls the list to 3");
	f.key(0x26);
	check(count, list.selected() == 6 && list.top() == 3, "up");
	f.key(0x24);
	check(count, list.selected() == 0 && list.top() == 0, "home");
	f.key(0x23);
	check(count, list.selected() == 7 && list.top() == 3, "end");
	f.send(kMouseWheel, 100, 100, 120 << 16);
	check(count, list.selected() == 6, "the wheel up");
	f.send(kMouseWheel, 100, 100, static_cast<int>(static_cast<uint>(-120) << 16));
	check(count, list.selected() == 7, "the wheel down");
	list.select(4);
	debug("DT agwidgets stripedlist item 20 20 220 170 30 %d %d %d", list.selected(), list.top(), list.childCount());
	list.addDivider(60);
	list.addDivider(40);
	f.paint(list);
	f.end();

	list.clear();
	check(count, list.childCount() == 0 && list.selected() == -1 && list.top() == 0, "the list is cleared");

	ItemList items(&root, Area(300, 20, 500, 170), nullptr);

	Label first(&items, "one");
	Label second(&items, "two");
	root._commands.clear();
	second.notifyParent(0);
	check(count, root._commands.size() == 1 && root._commands[0] == Common::String::format("%d:1", items.index()), "an item list reports the index of the row");
	check(count, items.childCount() == 2 && first.index() == 0, "two rows");
}

// TabBar_paint (40C6A0)
void testTabs(Fixture &f, Counter &count) {
	Parent root;

	f.begin("tabbar", "3");

	TabBar tabs(&root);

	tabs.addTextTab("tt_ok");
	tabs.addTextTab("tt_cancel");
	tabs.addTextTab("tt_help");
	check(count, tabs.tabs() == 3, "three tabs");
	tabs.setCurrent(1);
	check(count, root._commands.size() == 1 && root._commands[0] == "0:1", "the current tab goes to the parent");
	check(count, tabs.area()._right > tabs.area()._left + 100, "the bar grew");
	debug("DT agwidgets tabbar item %s %s", rectText(tabs.area()).c_str(), oneLine(f._res.getText("tt_ok") + "," + f._res.getText("tt_cancel") + "," + f._res.getText("tt_help")).c_str());
	f.paint(tabs);

	const int x = tabs.area()._left + 8;

	f.send(kLeftDown, x + 2 * (tabs.area()._right - tabs.area()._left) / 3, tabs.area()._top + 10);
	check(count, tabs.current() == 2, "a click on the last tab");
	f.end();
}

// Dialog_paint (408DB0), Dialog_createButtons (4091F0), the keys
void testDialog(Fixture &f, Counter &count) {
	Parent root;

	f._ui.setMainScreen(&root);
	f.begin("dialog", "0");

	{
		TestDialog dialog(Area(0, 0, 400, 300), "tt_ok", Dialog::kOk | Dialog::kCancel | Dialog::kHelp | Dialog::kMinimize | Dialog::kCenter);

		dialog.createButtons();
		check(count, f._app.frames().size() == 1 && f._app.frames().modals() == 1, "the dialog is on the frame list");
		check(count, dialog.okButton() && dialog.cancelButton() && dialog.helpButton() && dialog.minimizeButton(), "the four buttons");
		check(count, dialog.okButton()->index() == -2 && dialog.cancelButton()->index() == -3, "the ids of the buttons");
		check(count, dialog.area()._left == (217 + 968 - 400) / 2 && dialog.area()._top == (3 + 724 - 300) / 2, "the dialog is centred");
		check(count, dialog.cancelButton()->area()._right - dialog.cancelButton()->area()._left == 30, "a button is 30 wide");
		debug("DT agwidgets dialog item %s %d %s", rectText(dialog.area()).c_str(), dialog.style(), oneLine(f._res.getText("tt_ok")).c_str());
		debug("DT agwidgets dialog buttons %s %s %s %s", rectText(dialog.cancelButton()->area()).c_str(), rectText(dialog.okButton()->area()).c_str(),
		      rectText(dialog.helpButton()->area()).c_str(), rectText(dialog.minimizeButton()->area()).c_str());
		f.paint(dialog);
		f.end();

		f.key(13);
		check(count, dialog._log == "ok close ", "enter is ok");
		dialog._log.clear();
		f.key(27);
		check(count, dialog._log == "cancel close ", "escape is cancel");
		dialog.cancelButton()->disable();
		dialog._log.clear();
		f.key(27);
		check(count, dialog._log == "ok close ", "escape with a disabled cancel button falls to ok");
		dialog.okButton()->disable();
		dialog._log.clear();
		f.key(13);
		check(count, dialog._log.empty(), "enter with a disabled ok button");
		dialog.setActive(false);
		dialog.okButton()->enable();
		f.key(13);
		check(count, dialog._log.empty(), "an inactive dialog takes no key");
	}

	check(count, f._app.frames().size() == 0 && f._app.frames().modals() == 0 && f._app.dispatcher().listeners() == 0, "the dialog and its buttons are gone");
	f._ui.setMainScreen(nullptr);
}

// the text of the wrap and the lines
void testText(Fixture &f, Counter &count) {
	FontData *font = f._res.getFont(0);
	TextLines lines;

	f.begin("wrap", "1");
	wrapWords(f._screen, font, "one two three four five six seven\n\nlast", 90, lines);
	check(count, lines.size() >= 3, "the text wraps");

	for (uint i = 0; i < lines.size(); i++)
		debug("DT agwidgets wrap line %u %s", i, oneLine(lines[i]).c_str());

	TextLines parts;

	check(count, splitText("  a  b c  ", " ", parts) == 3 && parts[0] == "a" && parts[2] == "c", "the split drops the empty parts");
}

}

bool selfTestAnigamesWidgets(const Common::String &what) {
	if (what != "agwidgets")
		return false;

	vrtBind16(g_ngi->_backgroundSurface.w, g_ngi->_backgroundSurface.h);

	Counter count;
	Fixture f;

	testSizes(f);
	testText(f, count);
	testTooltip(f, count);
	testLabel(f, count);
	testButtons(f, count);
	testCheckBox(f, count);
	testTextInput(f, count);
	testBars(f, count);
	testBoxes(f, count);
	testLists(f, count);
	testTabs(f, count);
	testDialog(f, count);
	debug("DT agwidgets checks %u failed %u", count._done, count._failed);

	return true;
}

} // namespace DT
} // namespace NGI

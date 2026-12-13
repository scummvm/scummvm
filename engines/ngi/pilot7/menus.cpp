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

#include "common/memstream.h"
#include "common/savefile.h"
#include "common/system.h"

#include "engines/metaengine.h"

#include "graphics/thumbnail.h"

#include "ngi/ngi.h"
#include "ngi/gameloader.h"
#include "ngi/gfx.h"
#include "ngi/messages.h"
#include "ngi/objects.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/utils.h"
#include "ngi/pilot7/pilot7.h"
#include "ngi/pilot7/framework.h"
#include "ngi/pilot7/ui.h"

namespace NGI {

namespace Pilot7 {

static int mouseX() {
	return g_ngi->_mouseScreenPos.x;
}

static int mouseY() {
	return g_ngi->_mouseScreenPos.y;
}

// Scene_setPictureObjectsFlag4 (403F20): all pictures get the flag 4 (visible) or lose it
static void setPicturesFlag4(Scene *scene, int visible) {
	for (uint i = 0; i < scene->_pictureObjects.size(); i++) {
		PictureObject *pic = scene->_pictureObjects[i];

		if (visible)
			pic->setFlags(pic->_flags | 4);
		else
			pic->setFlags(pic->_flags & 0xFFFB);
	}
}

// the node SCORING of the project var tree
static GameVar *scoringNode() {
	return g_gameVarRoot->_subVars->getSubVarByName("SCORING");
}

// scoring_getDifficulty (406030)
const char *scoring_getDifficulty() {
	return GameVar_getAttrAsString(scoringNode(), "difficulty");
}

// scoring_setDifficulty (406050)
int scoring_setDifficulty(const char *difficulty) {
	return GameVar_setAttrAsString(scoringNode(), "difficulty", difficulty);
}

// fileExists (42B700): the save file of the ScummVM slot
static bool slotExists(int slot) {
	return g_system->getSavefileManager()->exists(g_ngi->getSaveStateName(slot));
}

// the modal stack dword_47612C: the new modal links the one that was on top
void modalOpen(BaseModalObject *modal) {
	modal->_parentObj = g_ngi->_modalObject;
	g_ngi->_modalObject = modal;
}

bool modalActive() {
	return g_ngi->_modalObject != nullptr;
}

// updateScreen (401660) with a modal on top: init, update, modal_onClose when over
void modalStep(int counterdiff) {
	BaseModalObject *modal = g_ngi->_modalObject;

	if (!modal)
		return;

	if (modal->init(counterdiff)) {
		// init may have replaced the modal (the credits make the menu): the one on top is drawn
		g_ngi->_modalObject->update();
		return;
	}

	modal_onClose(modal);

	g_ngi->_modalObject = modal->_parentObj;

	if (g_ngi->_modalObject) {
		Modal7 *below = dynamic_cast<Modal7 *>(g_ngi->_modalObject);

		if (below)
			below->onChildClosed(modal);
	}

	delete modal;
}

// openOptionsMenu (406290)
void openOptionsMenu() {
	BaseModalObject *previous = g_ngi->_modalObject;
	Menu *menu = new Menu();

	g_ngi->_modalObject = menu;
	menu->_parentObj = previous;
}

// openLevelQuitMenu (4062F0)
void openLevelQuitMenu() {
	BaseModalObject *previous = g_ngi->_modalObject;
	LevelQuitDlg *dlg = new LevelQuitDlg();

	g_ngi->_modalObject = dlg;
	dlg->_parentObj = previous;
}

// modal_onClose (406350)
void modal_onClose(BaseModalObject *modal) {
	Modal7 *modal7 = dynamic_cast<Modal7 *>(modal);

	if (modal7 && modal7->_result == 3633)
		profile_abandonScene(g_profile);
}

// menu_ctor (4288D0)
Menu::Menu() {
	_scene = g_ngi->findScene(3451);
	_fromCredits = 0;
	_rect = g_ngi->_sceneRect;

	setPicturesFlag4(_scene, 0);

	addWidget(new UiButton(_scene, 10001, 3452));
	addWidget(new UiButton(_scene, 10007, 3535));
	addWidget(new UiButton(_scene, 10002, 3453));
	addWidget(new UiButton(_scene, 10003, 3455));
	addWidget(new UiButton(_scene, 10004, 3454));
	addWidget(new UiButton(_scene, 10005, 3456));
	addWidget(new UiButton(_scene, 10006, 3463));

	UiSlider *music = new UiSlider(_scene, 258, 374, 218, 10010, 3459, 3460, 0);

	music->setValue((double)getMusicVolume() * 0.00392156862745098);
	addWidget(music);

	UiSlider *sound = new UiSlider(_scene, 258, 374, 322, 10011, 3461, 3462, 0);

	sound->setValue((double)(g_ngi->_sfxVolume + 3000) * 0.0003333333333333333);
	addWidget(sound);

	if (g_ngi->_sfxVolume > -3000)
		_scene->findPictureObjectById(3457, 0)->setFlags(4);

	if (getMusicVolume() > 0)
		_scene->findPictureObjectById(3458, 0)->setFlags(4);

	const char *difficulty = scoring_getDifficulty();

	if (!strcmp(difficulty, "EASY")) {
		_scene->findPictureObjectById(3540, 0)->setFlags(4);
		addWidget(new UiButton(_scene, 3540, 3676));
	} else if (!strcmp(difficulty, "NORMAL")) {
		_scene->findPictureObjectById(3541, 0)->setFlags(4);
		addWidget(new UiButton(_scene, 3540, 3677));
	} else if (!strcmp(difficulty, "HARD")) {
		_scene->findPictureObjectById(3542, 0)->setFlags(4);
		addWidget(new UiButton(_scene, 3540, 3678));
	}

	_widgets[6]->setEnabled(g_cheatPicker);
}

// menu_close (42B2E0)
int Menu::close() {
	if (!_fromCredits) {
		if (_result < 0)
			_result = 0;

		g_ngi->_sceneRect = _rect;

		return 1;
	}

	restartGame();

	if (this != g_ngi->_modalObject) {
		delete this;

		return 1;
	}

	if (_result < 0)
		_result = 0;

	return 0;
}

// menu_handleMessage (428E80)
bool Menu::handleMessage(Command *cmd) {
	UiScreen::handleMessage(cmd);

	if (cmd->_cmd != kCmdMessage)
		return false;

	switch (cmd->_messageNum) {
	case 10004: {
		SaveDlg *dlg = new SaveDlg();

		dlg->_parentObj = this;
		g_ngi->_modalObject = dlg;
		return true;
		}
	case 10001:
		close();
		return true;
	case kMsgKeyDown:
		if (cmd->_param == 27) {
			close();
		} else {
			cheatCodeInput(cmd->_param);
			_widgets[6]->setEnabled(g_cheatPicker);
		}

		return false;
	case 3540: {
		DifficultyDlg *dlg = new DifficultyDlg();

		dlg->_parentObj = this;
		dlg->_newGame = 0;
		g_ngi->_modalObject = dlg;
		return false;
		}
	case 10002: {
		ExitDlg *dlg = new ExitDlg();

		dlg->_parentObj = this;
		g_ngi->_modalObject = dlg;
		return true;
		}
	case 10003: {
		LoadDlg *dlg = new LoadDlg();

		dlg->_parentObj = this;
		g_ngi->_modalObject = dlg;
		return true;
		}
	case 10005: {
		ModalCredits *credits = new ModalCredits();

		credits->_parentObj = this;
		g_ngi->_modalObject = credits;
		return true;
		}
	case 10006: {
		ScenePicker *picker = new ScenePicker();

		picker->_parentObj = _parentObj;
		g_ngi->_modalObject = picker;
		delete this;
		return true;
		}
	case 10007: {
		DifficultyDlg *dlg = new DifficultyDlg();

		dlg->_parentObj = this;
		dlg->_newGame = 1;
		g_ngi->_modalObject = dlg;
		return true;
		}
	case 10010:
		g_ngi->setMusicVolume(255 * cmd->_param / 1000);
		_scene->findPictureObjectById(3458, 0)->setFlags(cmd->_param > 0 ? 4 : 0);
		return false;
	case 10011:
		g_ngi->_sfxVolume = 3000 * cmd->_param / 1000 - 3000;

		if (g_ngi->_sfxVolume > -3000) {
			_scene->findPictureObjectById(3457, 0)->setFlags(4);
		} else {
			g_ngi->_sfxVolume = -10000;
			_scene->findPictureObjectById(3457, 0)->setFlags(0);
		}

		g_ngi->updateSoundVolume();
		return false;
	default:
		return false;
	}
}

// menu_onChildClosed (429240)
void Menu::onChildClosed(BaseModalObject *child) {
	Modal7 *closed = dynamic_cast<Modal7 *>(child);

	if (!closed)
		return;

	if (closed->_result == 10003) {
		if (_parentObj) {
			delete _parentObj;
			_parentObj = nullptr;
		}

		close();
		return;
	}

	if (closed->_result != 10101)
		return;

	DifficultyDlg *dlg = static_cast<DifficultyDlg *>(closed);

	if (dlg->_newGame) {
		if (_parentObj) {
			delete _parentObj;
			_parentObj = nullptr;
		}

		scoring_setDifficulty(dlg->getDifficulty());

		if (!_fromCredits)
			restartGame();

		close();
		return;
	}

	char previous[260];

	Common::strlcpy(previous, scoring_getDifficulty(), sizeof(previous));

	if (!strcmp(previous, "EASY"))
		_scene->findPictureObjectById(3540, 0)->setFlags(0);
	else if (!strcmp(previous, "NORMAL"))
		_scene->findPictureObjectById(3541, 0)->setFlags(0);
	else if (!strcmp(previous, "HARD"))
		_scene->findPictureObjectById(3542, 0)->setFlags(0);

	scoring_setDifficulty(dlg->getDifficulty());

	delete _widgets.back();
	_widgets.back() = nullptr;

	const char *difficulty = scoring_getDifficulty();

	if (!strcmp(difficulty, "EASY")) {
		_scene->findPictureObjectById(3540, 0)->setFlags(4);
		_widgets.back() = new UiButton(_scene, 3540, 3676);
	} else if (!strcmp(difficulty, "NORMAL")) {
		_scene->findPictureObjectById(3541, 0)->setFlags(4);
		_widgets.back() = new UiButton(_scene, 3540, 3677);
	} else if (!strcmp(difficulty, "HARD")) {
		_scene->findPictureObjectById(3542, 0)->setFlags(4);
		_widgets.back() = new UiButton(_scene, 3540, 3678);
	}

	if (!strcmp(difficulty, previous) || profile_getCurrentId(g_profile) == profile_getRoomOf(g_profile, profile_getCurrentId(g_profile)))
		_result = 0;
	else
		_result = 3633;

	close();
}

// exitDlg_ctor (429E70)
ExitDlg::ExitDlg() {
	_scene = nullptr;

	Scene *scene = g_ngi->findScene(3451);

	addWidget(new UiImage(scene, 3464));
	addWidget(new UiButton(scene, 10001, 3465));
	addWidget(new UiButton(scene, 10002, 3466));
}

// exitDlg_handleMessage (42A0F0)
bool ExitDlg::handleMessage(Command *cmd) {
	UiScreen::handleMessage(cmd);

	if (cmd->_cmd != kCmdMessage)
		return false;

	if (cmd->_messageNum != 10001) {
		if (cmd->_messageNum == 10002) {
			_result = 0;
			return true;
		}

		return false;
	}

	NGIEngine::quitGame();

	_result = 0;

	return true;
}

// saveSlot_getDateGlyph (42A8B0)
static Glyph getDateGlyph(char ch) {
	Scene *scene = g_ngi->findScene(3451);
	Movement *mov = scene->findAniObjectById(3473, -1)->getMovement(3474);
	Glyph glyph;

	switch (ch) {
	case '.':
		glyph.texture = scene->findPictureObjectById(3479, 0)->_picture;
		break;
	case '1':
		glyph.phase = mov->_prevStatic;
		break;
	case '0':
		glyph.phase = mov->getPhase(8);
		break;
	default:
		if (ch > '1' && ch <= '9')
			glyph.phase = mov->getPhase(ch - '2');
		break;
	}

	return glyph;
}

// saveSlot_ctor (42A970)
SaveSlot::SaveSlot(Scene *scene, int msg, int emptyId, int highlightId, int left, int top, int right, int bottom, int index, int saving) {
	_msg = msg;
	_left = left;
	_bottom = bottom;
	_right = right;
	_top = top;
	_index = index;
	_slot = index;
	_saving = saving;
	_hovered = 0;
	_highlight = scene->findPictureObjectById((int16)highlightId, 0)->_picture;

	memset(_glyphPos, 0, sizeof(_glyphPos));

	if (!readFileDate(_slot)) {
		Texture *empty = scene->findPictureObjectById((int16)emptyId, 0)->_picture;

		for (int i = 0; i < 16; i++)
			_glyphs[i] = Glyph();

		_glyphs[0].texture = empty;
		_glyphPos[0][0] = (_left + _right) / 2 - empty->getDimensions().x / 2;
		_glyphPos[0][1] = (_top + _bottom) / 2 - empty->getDimensions().y / 2;
	}
}

// saveSlot_readFileDate (42AC50): the date of the save of the ScummVM slot
bool SaveSlot::readFileDate(int slot) {
	Common::ScopedPtr<Common::InSaveFile> file(g_system->getSavefileManager()->openForLoading(g_ngi->getSaveStateName(slot)));

	if (!file)
		return false;

	ExtendedSavegameHeader header;

	if (!MetaEngine::readSavegameHeader(file.get(), &header))
		return false;

	const Common::String text = Common::String::format("%02d.%02d.%04d %02d.%02d", (header.date >> 24) & 0xFF,
			(header.date >> 16) & 0xFF, header.date & 0xFFFF, (header.time >> 8) & 0xFF, header.time & 0xFF);
	int x = 0;

	for (int i = 0; i < 16; i++) {
		_glyphs[i] = getDateGlyph(text[i]);

		if (_glyphs[i].isSet()) {
			_glyphPos[i][0] = x;
			_glyphPos[i][1] = -_glyphs[i].height();
		}

		if (text[i] == '.')
			x += 5;
		else
			x += 10;
	}

	for (int i = 0; i < 16; i++) {
		_glyphPos[i][0] += (_left + _right) / 2 - x / 2;
		_glyphPos[i][1] += (_top + _bottom) / 2 + _glyphs[0].height() / 2;
	}

	return true;
}

// saveSlot_updateHover (42AAC0)
void SaveSlot::updateHover() {
	if (mouseX() < _left || mouseX() > _right || mouseY() < _top || mouseY() > _bottom) {
		_hovered = 0;
		return;
	}

	if (_saving || _glyphs[1].isSet()) {
		g_ngi->_cursorId = 381;
		_hovered = 1;
	}
}

// saveSlot_onClick (42AB20)
void SaveSlot::onLeftDown() {
	if (mouseX() < _left || mouseX() > _right || mouseY() < _top || mouseY() > _bottom)
		return;

	if (!_saving && !_glyphs[1].isSet())
		return;

	Command *cmd = new Command(0, kCmdMessage, _msg, 0, 0, 0, 1, 0, 0, 0);

	cmd->_excFlags |= 3;
	cmd->_param = _index;
	cmd->handle();
}

// saveSlot_draw (42ABF0)
void SaveSlot::draw() {
	for (int i = 0; i < 16; i++) {
		if (_glyphs[i].isSet())
			_glyphs[i].render(_glyphPos[i][0], _glyphPos[i][1]);
	}

	if (_hovered)
		_highlight->render(_left, _top, 0, 0);
}

// loadDlg_ctor (42A170)
LoadDlg::LoadDlg() {
	_scene = nullptr;

	Scene *scene = g_ngi->findScene(3451);

	addWidget(new UiImage(scene, 3469));

	for (int i = 0, y = 145; y < 397; i++, y += 36)
		addWidget(new SaveSlot(scene, 10003, 3477, 3480, 324, y, 479, y + 31, i, 0));

	addWidget(new UiButton(scene, 10001, 3471));
	addWidget(new UiButton(scene, 10002, 3472));

	if (!slotExists(10))
		return;

	addWidget(new UiImage(scene, 3679));
	addWidget(new UiButton(scene, 3679, 3681));
}

// loadDlg_handleMessage (42A470)
bool LoadDlg::handleMessage(Command *cmd) {
	UiScreen::handleMessage(cmd);

	if (cmd->_cmd != kCmdMessage)
		return false;

	switch (cmd->_messageNum) {
	case 10002:
	case 10001:
		_result = 0;
		return true;
	case 3679:
		loadGameFromFile(10);
		_result = 10003;
		return true;
	case 10003:
		loadGameFromFile(static_cast<SaveSlot *>(_widgets[cmd->_param + 1])->getSlot());
		_result = 10003;
		return true;
	default:
		return false;
	}
}

// saveDlg_ctor (42A530)
SaveDlg::SaveDlg() {
	_scene = nullptr;

	Scene *scene = g_ngi->findScene(3451);

	addWidget(new UiImage(scene, 3468));

	for (int i = 0, y = 145; y < 397; i++, y += 36)
		addWidget(new SaveSlot(scene, 10003, 3477, 3480, 324, y, 479, y + 31, i, 1));

	addWidget(new UiButton(scene, 10001, 3470));
	addWidget(new UiButton(scene, 10002, 3472));
}

// saveDlg_handleMessage (42A840)
bool SaveDlg::handleMessage(Command *cmd) {
	UiScreen::handleMessage(cmd);

	if (cmd->_cmd != kCmdMessage)
		return false;

	if (cmd->_messageNum == 10001 || cmd->_messageNum == 10002) {
		_result = 0;
		return true;
	}

	if (cmd->_messageNum == 10003) {
		saveGameToFile(static_cast<SaveSlot *>(_widgets[cmd->_param + 1])->getSlot());
		_result = 10003;
		return true;
	}

	return false;
}

// difficultyDlg_ctor (42AE10)
DifficultyDlg::DifficultyDlg() {
	_scene = nullptr;

	Scene *scene = g_ngi->findScene(3451);

	Common::strlcpy(_difficulty, scoring_getDifficulty(), sizeof(_difficulty));

	addWidget(new UiImage(scene, 3536));
	addWidget(new UiButton(scene, 10101, 3537));
	addWidget(new UiButton(scene, 10102, 3577));

	UiSlider *slider = new UiSlider(scene, 316, 532, 294, 10110, 3538, 3539, 3);

	addWidget(slider);

	if (!strcmp(_difficulty, "EASY"))
		slider->setValue(0.0);
	else if (!strcmp(_difficulty, "NORMAL"))
		slider->setValue(0.5);
	else if (!strcmp(_difficulty, "HARD"))
		slider->setValue(1.0);

	_newGame = 0;
}

// difficultyDlg_handleMessage (42B200)
bool DifficultyDlg::handleMessage(Command *cmd) {
	UiScreen::handleMessage(cmd);

	if (cmd->_cmd != kCmdMessage)
		return false;

	switch (cmd->_messageNum) {
	case 10101:
		_result = 10101;
		return true;
	case 10102:
		_result = 10102;
		return true;
	case 10110: {
		const double value = (double)cmd->_param * 0.002;
		const double half = value < 0.0 ? -0.5 : 0.5;
		const int step = (int)(int64)(value + half);

		if (step == 0)
			Common::strlcpy(_difficulty, "EASY", sizeof(_difficulty));
		else if (step == 1)
			Common::strlcpy(_difficulty, "NORMAL", sizeof(_difficulty));
		else if (step == 2)
			Common::strlcpy(_difficulty, "HARD", sizeof(_difficulty));

		return true;
		}
	default:
		return false;
	}
}

// levelQuitDlg_ctor (42B370)
LevelQuitDlg::LevelQuitDlg() {
	Scene *scene = g_ngi->findScene(379);

	_scene = nullptr;
	_below = g_ngi->_currentScene;
	_rect = Common::Rect(0, 0, 800, 600);
	_savedRect = Common::Rect(0, 0, 0, 0);

	addWidget(new UiImage(scene, 3632));
	addWidget(new UiButton(scene, 3633, 3633));
	addWidget(new UiButton(scene, 3634, 3634));
}

// levelQuitDlg_handleMessage (42B630)
bool LevelQuitDlg::handleMessage(Command *cmd) {
	UiScreen::handleMessage(cmd);

	if (cmd->_cmd != kCmdMessage)
		return false;

	if (cmd->_messageNum == 3633) {
		_result = 3633;
		return true;
	}

	if (cmd->_messageNum == 3634) {
		_result = 3634;
		return true;
	}

	return false;
}

// levelQuitDlg_update (42B680)
void LevelQuitDlg::update() {
	if (!_savedRect.right)
		_savedRect = g_ngi->_sceneRect;

	g_ngi->_sceneRect = _savedRect;
	_below->draw();
	InfoPanel_draw(g_infoPanel);
	g_ngi->_sceneRect = _rect;
	UiScreen::update();
	g_ngi->_sceneRect = _savedRect;
}

// scenePicker_ctor (428360)
ScenePicker::ScenePicker() {
	_scene = g_ngi->findScene(350);
	_hover = _scene->findPictureObjectById(378, 0);
	_result = -1;

	setPicturesFlag4(_scene, 1);
	_hover->setFlags(_hover->_flags & 0xFFFB);
}

// scenePicker_init (428490)
bool ScenePicker::init(int counterdiff) {
	const uint16 id = _scene->getPictureObjectIdAtPos(g_ngi->_mouseVirtX, g_ngi->_mouseVirtY);

	if (id) {
		_hover->setFlags(_hover->_flags | 4);

		PictureObject *pic = _scene->findPictureObjectById(id, 0);

		_hover->setPos((int)pic->_x, (int)pic->_y);
		g_ngi->_cursorId = 381;
	} else {
		_hover->setFlags(_hover->_flags & 0xFFFB);
		g_ngi->_cursorId = 380;
	}

	if (_result < 0) {
		g_ngi->setCursor(g_ngi->_cursorId);

		return true;
	}

	if (_result > 0) {
		Command *cmd = new Command(350, kCmdMessage, kMsgPreloadScene, 0, 0, 0, 1, 0, 0, 0);

		cmd->_param = _result;
		cmd->_excFlags |= 3;
		cmd->postMessage();
	}

	return false;
}

// MainMenu_update (428480): the scene is drawn
void ScenePicker::update() {
	_scene->render();
}

// scenePicker_handleMessage (4285A0)
bool ScenePicker::handleMessage(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return false;

	if (cmd->_messageNum == kMsgLButtonDown) {
		const uint16 id = _scene->getPictureObjectIdAtPos(g_ngi->_mouseVirtX, g_ngi->_mouseVirtY);

		if (id) {
			_result = id;
			return true;
		}
	} else if (cmd->_messageNum == kMsgKeyDown && cmd->_param == 27) {
		_result = 0;
		return true;
	}

	return false;
}

// the footer that ScummVM reads for the list of the saves, as GameLoader::writeSavegame
static void writeSaveFooter(Common::OutSaveFile *file, const Common::String &description) {
	const uint headerPos = file->pos();
	ExtendedSavegameHeader header;

	Common::strcpy_s(header.id, "SVMCR");
	header.version = NGI_SAVEGAME_VERSION;

	TimeDate curTime;
	g_system->getTimeAndDate(curTime);

	header.date = ((curTime.tm_mday & 0xFF) << 24) | (((curTime.tm_mon + 1) & 0xFF) << 16) | ((curTime.tm_year + 1900) & 0xFFFF);
	header.time = ((curTime.tm_hour & 0xFF) << 8) | ((curTime.tm_min) & 0xFF);
	header.playtime = g_ngi->getTotalPlayTime() / 1000;

	file->write(header.id, 6);
	file->writeByte(header.version);
	file->writeUint32LE(header.date);
	file->writeUint16LE(header.time);
	file->writeUint32LE(header.playtime);

	const Common::String desc(description.c_str(), MIN(255u, description.size()));

	file->writeByte(desc.size());
	file->writeString(desc);
	file->writeByte(0);

	Graphics::saveThumbnail(*file);

	file->writeUint32LE(headerPos);
}

// saveGameToFile (406490): the archive of the profile in the save file of the ScummVM slot
bool saveGame(int slot, const Common::String &description) {
	Common::MemoryWriteStreamDynamic stream(DisposeAfterUse::YES);
	MfcArchive archive(&stream);

	profile_serialize(g_profile, archive, false);

	Common::OutSaveFile *file = g_system->getSavefileManager()->openForSaving(g_ngi->getSaveStateName(slot));

	if (!file) {
		warning("Cannot open the save of the slot %d for writing", slot);
		return false;
	}

	file->write(stream.getData(), stream.size());

	writeSaveFooter(file, description);

	file->finalize();

	delete file;

	return true;
}

void saveGameToFile(int slot) {
	TimeDate curTime;

	g_system->getTimeAndDate(curTime);

	saveGame(slot, Common::String::format("%02d.%02d.%04d %02d.%02d", curTime.tm_mday, curTime.tm_mon + 1, curTime.tm_year + 1900,
			curTime.tm_hour, curTime.tm_min));
}

// loadGameFromFile (406540)
bool loadGame(int slot) {
	Common::ScopedPtr<Common::InSaveFile> file(g_system->getSavefileManager()->openForLoading(g_ngi->getSaveStateName(slot)));

	if (!file) {
		warning("Cannot open the save of the slot %d for reading", slot);
		return false;
	}

	{
		MfcArchive archive(file.get());

		if (!profile_serialize(g_profile, archive, true))
			return false;
	}

	g_ngi->stopAllSoundStreams();
	g_ngi->stopSoundStream2();

	if (profile_getCurrentId(g_profile))
		switchSceneWithLoading(profile_getRoomOf(g_profile, profile_getCurrentId(g_profile)));
	else
		g_ngi->_gameLoader->preloadScene(321, 3518);

	return true;
}

void loadGameFromFile(int slot) {
	loadGame(slot);
}

// the main menu is only reachable in the rooms; a save is the profile
bool canSaveGame() {
	return g_profile->cur >= 0 && !g_profile->sceneNode && !g_ngi->_modalObject;
}

} // End of namespace Pilot7

} // End of namespace NGI

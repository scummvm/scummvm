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

#include "ngi/ngi.h"
#include "ngi/gfx.h"
#include "ngi/adv/mdream/mdream.h"
#include "ngi/adv/mdream/runtime.h"

namespace NGI {

namespace Mdream {

namespace {

enum {
	kMsgMouseDown = 1003,
	kMsgMouseMove = 2000,
	kMsgMouseUp = 2001
};

enum {
	kButtonNew = 0,
	kButtonLoad = 1,
	kButtonQuit = 2,
	kButtonHelp = 3,
	kSliderAux = 4,
	kSliderCd = 5
};

enum {
	kResultNone = 0,
	kResultQuit = 1,
	kResultClose = 2,
	kResultStage = 3
};

// the buttons of the dialog (MenuPanel_initButtonSize 416290, MenuPanel_initButtonRects 4162B0)
const int kButtonWidth = 64;
const int kButtonHeight = 55;
const int kButtonTop = 119;
const int kButtonLeft[4] = { 44, 108, 175, 239 };

// the sliders: the track of 210 pixels starts 52 pixels right of the dialog
const int kSliderStart = 52;
const int kSliderLength = 210;
const int kCdSliderY = 68;
const int kAuxSliderY = 52;

const uint16 kStageGoat1 = 340;
const uint16 kStageFinished = 356;
const uint16 kStageStart = 2;

// the build of 1999: the track of the sliders starts one pixel further, the new game has one stage
const int kSliderStartCz = 53;

/** The panel of the menu (MenuPanel 415D90): the dialog, the two sliders and the help picture */
class MenuPanel : public MenuDialog {
public:
	MenuPanel(Runtime *runtime, bool helpOnly);
	~MenuPanel() override;

	int handleMessage(Message *msg) override;
	void draw() override;

private:
	/** MenuPanel_hitTest (416380) */
	int hitTest(const Common::Point &pos) const;
	/** The help picture is shown in the middle of the dialog place */
	void showHelp();
	/** The sound that the slider of the waves makes (the message 830 goes to the timers and sounds) */
	void playSliderSound();

	Runtime *_runtime;
	Common::ScopedPtr<BigPicture> _dialog;
	Common::ScopedPtr<BigPicture> _cd;
	Common::ScopedPtr<BigPicture> _aux;
	Common::ScopedPtr<BigPicture> _help;
	Common::Point _pressed;
	/** The volume of the CD when the menu opened (only kept while a track waits) */
	uint16 _savedCdVolume;
	float _savedScrollX;
	float _savedScrollY;
	Common::Point _dragOffset;
	/** The slider that is dragged (1999 build) */
	BigPicture *_drag;
};

// sub_407690 (200404): the pictures of the menu are in the folder of the scene
static Common::Path menuPicture(int sceneId, const char *name) {
	if (!looseTree())
		return Common::Path(name);

	return Common::Path(Common::String::format("%04d\\%s", sceneId, name));
}

MenuPanel::MenuPanel(Runtime *runtime, bool helpOnly) : _runtime(runtime), _pressed(-1, -1), _savedCdVolume(0), _savedScrollX(0.0f), _savedScrollY(0.0f), _drag(nullptr) {
	NGI::Scene *scene = g_ngi->_currentScene;

	if (helpOnly) {
		showHelp();
	} else {
		const int sceneId = scene->_sceneId;
		const Common::Rect &view = g_ngi->_sceneRect;

		g_ngi->_currArchive = scene->_libHandle.get();

		_dialog.reset(new BigPicture(menuPicture(sceneId, "dlg.dib")));

		const Dims size = _dialog->getDimensions();

		// the dialog is in the middle of the screen, the one of the cottage a little to the right
		const int dialogX = view.left - size.x / 2 + (sceneId == 232 ? 0x19F : 0x140);
		const int dialogY = view.top - size.y / 2 + 0xF0;

		_dialog->_x = dialogX;
		_dialog->_y = dialogY;

		_cd.reset(new BigPicture(menuPicture(sceneId, "cd.dib")));
		_aux.reset(new BigPicture(menuPicture(sceneId, "wav.dib")));

		if (czechRules()) {
			_cd->_x = dialogX + kSliderStartCz + kSliderLength * static_cast<uint16>(runtime->_cdVolume) / 0xFFFF;
			_aux->_x = dialogX + kSliderStart + 1 + kSliderLength * (Runtime::kSfxRange - runtime->_sfxVolume) / Runtime::kSfxRange;
		} else {
			_cd->_x = dialogX + kSliderStart + kSliderLength * runtime->_cdVolume / 0xFFFF;
			_aux->_x = dialogX + kSliderStart + kSliderLength * runtime->_auxVolume / 0xFFFF;
		}

		_cd->_y = dialogY + kCdSliderY;
		_aux->_y = dialogY + kAuxSliderY;
	}

	if (runtime->cdPending())
		_savedCdVolume = runtime->_cdVolume;

	_savedScrollX = scene->_x;
	_savedScrollY = scene->_y;
	scene->_x = 0;
	scene->_y = 0;
}

// MenuPanel_close (416190)
MenuPanel::~MenuPanel() {
	if (_runtime->cdPending()) {
		_runtime->_cdVolume = _savedCdVolume;
		_runtime->cdApplyVolume();
	}

	NGI::Scene *scene = g_ngi->_currentScene;

	scene->_x = _savedScrollX;
	scene->_y = _savedScrollY;
}

// MenuPanel_draw (416240)
void MenuPanel::draw() {
	if (_help) {
		_help->render(-1, -1, 0, 0);
		return;
	}

	_dialog->render(-1, -1, 0, 0);
	_cd->render(-1, -1, 0, 0);
	_aux->render(-1, -1, 0, 0);
}

// MenuPanel_hitTest (416380): the buttons 0 to 3, the sliders 4 and 5, -1 for nothing
int MenuPanel::hitTest(const Common::Point &pos) const {
	const Common::Rect &view = g_ngi->_sceneRect;
	const Common::Point local(pos.x + view.left - _dialog->_x, pos.y + view.top - _dialog->_y);

	for (int i = 0; i < 4; i++) {
		const Common::Rect button(kButtonLeft[i], kButtonTop, kButtonLeft[i] + kButtonWidth, kButtonTop + kButtonHeight);

		if (button.contains(local))
			return i;
	}

	const int x = pos.x + view.left;
	const int y = pos.y + view.top;

	if (pictureHit(_cd.get(), x, y))
		return kSliderCd;

	return pictureHit(_aux.get(), x, y) ? kSliderAux : -1;
}

void MenuPanel::playSliderSound() {
	Message *msg = newMessage(0, 830);

	_runtime->tickTimersAndSounds(msg);
	delete msg;
}

void MenuPanel::showHelp() {
	NGI::Scene *scene = g_ngi->_currentScene;
	const int sceneId = scene->_sceneId;

	g_ngi->_currArchive = scene->_libHandle.get();

	_help.reset(new BigPicture(menuPicture(sceneId, "help.dib")));

	const Dims size = _help->getDimensions();
	const Common::Rect &view = g_ngi->_sceneRect;

	_help->_x = view.left - size.x / 2 + (sceneId == 232 ? 0x19F : 0x140);
	_help->_y = view.top - size.y / 2 + (sceneId == 232 ? 0xEF : 0xF0);
}

// MenuPanel_handleMessage (416450, 407B90)
int MenuPanel::handleMessage(Message *msg) {
	// the picture of the help alone (1999 build, F1) closes on any click
	if (!_dialog)
		return msg->_cmd == kMsgMouseDown || msg->_cmd == kMsgMouseUp ? kResultClose : kResultNone;

	const Common::Rect &view = g_ngi->_sceneRect;
	const int sceneX = view.left + msg->_x;
	const int sceneY = view.top + msg->_y;
	const int localX = sceneX - _dialog->_x;
	const bool cz = czechRules();
	int result = kResultNone;

	switch (msg->_cmd) {
	case kMsgMouseDown: {
		if (_help)
			return kResultClose;

		const Dims size = _dialog->getDimensions();

		// a click outside of the dialog closes it
		if (_dialog->_x > sceneX || _dialog->_y > sceneY || _dialog->_x + size.x < sceneX || _dialog->_y + size.y < sceneY)
			return kResultClose;

		const int hit = hitTest(Common::Point(msg->_x, msg->_y));

		if (hit > -1)
			_pressed = Common::Point(msg->_x, msg->_y);
		else
			_pressed = Common::Point(-1, -1);

		if (hit == kSliderAux) {
			_dragOffset = Common::Point(sceneX - _aux->_x, sceneY - _aux->_y);
			_drag = _aux.get();

			if (cz)
				playSliderSound();
		} else if (hit == kSliderCd) {
			_dragOffset = Common::Point(sceneX - _cd->_x, sceneY - _cd->_y);
			_drag = _cd.get();
		}

		break;
	}

	case kMsgMouseMove: {
		const int position = localX - _dragOffset.x;

		if (cz) {
			if (!_drag || !pictureHit(_drag, _pressed.x + view.left, _pressed.y + view.top))
				break;

			if (position > kSliderStart && position - kSliderStart < kSliderLength) {
				const int step = position - kSliderStart;

				if (_drag == _cd.get()) {
					_runtime->_cdVolume = 0xFFFF * step / kSliderLength;
					_runtime->_cdVolumeNominal = _runtime->_cdVolume;
					_runtime->cdApplyVolume();
					_cd->_x = sceneX - _dragOffset.x;
				} else {
					_runtime->_sfxVolume = Runtime::kSfxRange - step * Runtime::kSfxRange / kSliderLength;
					_runtime->refreshSounds();
					_aux->_x = sceneX - _dragOffset.x;
				}

				_pressed = Common::Point(msg->_x, msg->_y);
			}

			break;
		}

		if (position > kSliderStart && position - kSliderStart < kSliderLength) {
			const int hit = hitTest(_pressed);
			const int volume = 0xFFFF * (position - kSliderStart) / kSliderLength;

			if (hit == kSliderAux) {
				_runtime->_auxVolume = volume;
				_runtime->_auxVolumeNominal = volume;
				_aux->_x = sceneX - _dragOffset.x;
				_pressed = Common::Point(msg->_x, msg->_y);
			} else if (hit == kSliderCd) {
				_runtime->_cdVolume = volume;
				_runtime->_cdVolumeNominal = volume;
				_runtime->cdApplyVolume();
				_cd->_x = sceneX - _dragOffset.x;
				_pressed = Common::Point(msg->_x, msg->_y);
			}
		}

		break;
	}

	case kMsgMouseUp:
		if (_help)
			return cz ? kResultClose : kResultNone;

		_drag = nullptr;

		if (_pressed.x == -1 || _pressed.y == -1)
			break;

		if (hitTest(Common::Point(msg->_x, msg->_y)) == hitTest(_pressed)) {
			switch (hitTest(Common::Point(msg->_x, msg->_y))) {
			case kButtonNew:
				// the marker of a finished game decides which of the last stages the new game starts
				_stage = cz || !_runtime->finishedMarker() ? kStageFinished : kStageGoat1;
				result = kResultStage;
				break;

			case kButtonLoad:
				_stage = _runtime->hasSavedStage() ? _runtime->loadStageWord() : kStageStart;
				result = kResultStage;
				break;

			case kButtonQuit:
				result = kResultQuit;
				break;

			case kButtonHelp:
				showHelp();
				break;

			case kSliderAux:
				if (cz)
					playSliderSound();

				break;

			default:
				break;
			}
		}

		_pressed = Common::Point(-1, -1);
		break;

	default:
		break;
	}

	return result;
}

} // End of anonymous namespace

// MenuPanel_ctor (415D90, 4074C0)
MenuDialog *Runtime::createMenuDialog(bool helpOnly) {
	return new MenuPanel(this, helpOnly);
}

} // End of namespace Mdream

} // End of namespace NGI

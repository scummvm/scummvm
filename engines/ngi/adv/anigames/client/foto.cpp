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
#include "common/savefile.h"
#include "common/system.h"

#include "ngi/ngi.h"
#include "ngi/gfx.h"
#include "ngi/statics.h"
#include "ngi/adv/barmalei/motion.h"
#include "ngi/adv/anigames/core.h"
#include "ngi/adv/anigames/text.h"
#include "ngi/adv/anigames/client/foto.h"
#include "ngi/adv/anigames/client/tables.h"

namespace NGI {

namespace AniGames {

namespace {

// the pictures and animals of the hunt are in the scene 77
const uint16 kHuntScene = 77;

// the screen of the client and its middle (dword_100990BC .. dword_100990C8)
const int kScreenWidth = 1024;
const int kScreenHeight = 768;
const int kMiddleX = 512;
const int kMiddleY = 384;

// dword_10098730, dword_10098734, dword_10099178 and dword_1009917C
const int kNoMouse = -10000;

// the animal of the hunt that scores
const uint16 kScoringSpecies = 236;

// the sprite of the lens (dword_10098F18, dword_10098F1C) and its animation
const int kLensX = 817;
const int kLensY = 654;
const uint16 kLensAni = 223;
const uint16 kLensMove = 224;
const uint16 kLensPicture = 234;

const uint16 kPhotosLeft[] = { 562, 563, 564, 565, 566, 567, 568, 569, 570, 571 };

// FotoResult: the grid of the thumbnails (dword_10099120 .. dword_10099134), rc, stru_10099110
const int kThumbOriginX = 95;
const int kThumbOriginY = 35;
const int kThumbPitchX = 138;
const int kThumbPitchY = 180;
const int kThumbWidth = 132;
const int kThumbHeight = 95;
const float kThumbScale = 0.30941704f;
const uint32 kFrameColor = 10707732;

// rc, the hot rectangle of the export button, and stru_10099110, the corner that leaves the scene
Common::Rect exportRect() {
	return Common::Rect(300, 573, 725, 593);
}

Common::Rect exitRect() {
	return Common::Rect(945, 699, 993, 747);
}

bool inside(const Common::Rect &rect, int x, int y) {
	return x >= rect.left && x < rect.right && y >= rect.top && y < rect.bottom;
}

// dib_saveBmp32 (10004510): 32 bits per pixel, rows from the bottom; the file is in the save area
void saveBitmap(const Photo &photo) {
	const Common::String name = ConfMan.getActiveDomainName() + "-wwf_wallpaper.bmp";
	Common::OutSaveFile *file = g_system->getSavefileManager()->openForSaving(name, false);

	if (!file)
		return;

	file->writeUint16LE(0x4D42);
	file->writeUint32LE(4 * photo._width * photo._height + 54);
	file->writeUint32LE(0);
	file->writeUint32LE(54);
	file->writeUint32LE(40);
	file->writeUint32LE(photo._width);
	file->writeUint32LE(photo._height);
	file->writeUint16LE(1);
	file->writeUint16LE(32);

	for (int i = 0; i < 6; i++)
		file->writeUint32LE(0);

	for (int row = 0; row < photo._height; row++) {
		const byte *pixels = photo._data.data() + 2 * row * photo._width;

		for (int i = 0; i < photo._width; i++) {
			const uint16 value = READ_LE_UINT16(pixels + 2 * i);

			file->writeByte(value << 3);
			file->writeByte((value >> 3) & 0xFC);
			file->writeByte((value >> 8) & 0xF8);
			file->writeByte(0);
		}
	}

	delete file;
}

} // End of anonymous namespace

// FotoData_prepareSwitch (1000DFE0)
void FotoData::prepareSwitch(uint16 species) {
	if (_switching)
		error("Switching already started");

	_species = species;
	_switching = true;
}

// FotoData_switchDone (1000E060)
void FotoData::switchDone() {
	if (!_switching)
		error("Switching not in process");

	_switching = false;
}

// FotoData_add (1000E0B0)
void FotoData::add(Photo *photo, bool good) {
	if (_switching)
		error("Can't add foto on switching");

	if (_count == kMaxPhotos)
		error("Out of fotos limit");

	_photos[_count].reset(photo);
	_good[_count] = good;
	_count++;
}

// FotoData_get (1000E140)
Photo *FotoData::get(uint index) const {
	if (index >= kMaxPhotos)
		error("Out of fotos array");

	return _photos[index].get();
}

// FotoData_reset (1000E190)
void FotoData::reset() {
	for (uint i = 0; i < kMaxPhotos; i++) {
		_photos[i].reset();
		_good[i] = false;
	}

	_count = 0;
}

// FotoLook_ctor (1000E280), FotoLook_attach (1000E380)
FotoLook::FotoLook(GameSystem *system, const FotoData *data, int mode) : _system(system), _data(data), _mode(mode) {
	if (!_mode)
		_frame = _system->pictureObject(270, kHuntScene);

	_panel = _system->pictureObject(271, kHuntScene);
	_system->core()->fillRect(0, 0, 0, kScreenWidth, kScreenHeight);
}

// FotoLook_update (1000E510)
void FotoLook::update(int mouseX, int mouseY) {
	Core *core = _system->core();
	int x = static_cast<int>(static_cast<double>(mouseX - kMiddleX) * 1.5) + kMiddleX;
	int y = static_cast<int>(static_cast<double>(mouseY - kMiddleY) * 1.5) + kMiddleY;

	if (!_mode) {
		const Dims size = _frame->getFullSize();
		const int whole = _system->scene()->_pictureObjects[0]->getFullSize().x;

		x = CLIP(x, 0, kScreenWidth - size.x);
		y = CLIP(y, 0, kScreenHeight - size.y);

		// the original divides by the empty strip, a frame as wide as the screen would trap
		const int strip = kScreenWidth - size.x;
		const int scrollX = strip ? (whole - kScreenWidth) * x / strip : 0;

		_system->setSceneRect(Common::Rect(scrollX, y, kScreenWidth + scrollX - 1, kScreenHeight + y - 1));
		drawBorders(x, y);
		core->setAlphaBlend(1, 141);
		core->drawPicture(_frame, x + scrollX, 2 * y);
		_x = x;
		_y = y;
		core->setAlphaBlend(0, 0);
	}

	core->setAlphaBlend(1, 200);

	const Common::Rect view = _system->sceneRect();

	core->drawPicture(_panel, 850 + view.left, 50 + view.top);
	core->setAlphaBlend(1, 200);
	drawDigits(940 + view.left, 65 + view.top, FotoData::kMaxPhotos - _data->count());
	core->setAlphaBlend(0, 0);
}

// FotoLook_drawBorders (1000E910)
void FotoLook::drawBorders(int x, int y) {
	Core *core = _system->core();
	const Dims size = _frame->getFullSize();

	core->fillRect(0, 0, 0, x, kScreenHeight);
	core->fillRect(0, x + size.x, 0, kScreenWidth, kScreenHeight);
	core->fillRect(0, x, 0, x + size.x, y);
	core->fillRect(0, x, y + size.y, x + size.x, kScreenHeight);
}

// Digits_draw (10010520)
void FotoLook::drawDigits(int x, int y, uint number) {
	Core *core = _system->core();
	PictureObject *tens = _system->pictureObject(kPhotosLeft[number / 10], kHuntScene);
	PictureObject *ones = _system->pictureObject(kPhotosLeft[number % 10], kHuntScene);

	core->drawPicture(tens, x, y);
	core->drawPicture(ones, x + tens->getFullSize().x + 10, y);
}

// FotoLook_centerCursor (1000E9F0)
void FotoLook::centerCursor() {
	const Dims size = _frame->getFullSize();
	const int y = kMiddleY - size.y / 2;
	const int x = kMiddleX - size.x / 2;

	g_system->warpMouse(x, y);
	update(x, y);
}

// FotoLook_capture (1000EA70)
Photo *FotoLook::capture() {
	const Dims size = _frame->getFullSize();

	return _system->grabScreenRect(_x, _y, _x + size.x, _y + size.y);
}

// FotoLook_isAnimalInFrame (1000EB60)
bool FotoLook::isAnimalInFrame(AniObject *ani) {
	if (_data->species() != kScoringSpecies)
		return false;

	const Dims size = _frame->getFullSize();
	const Common::Rect frame(_x, _y, _x + size.x, _y + size.y);
	const Common::Rect view = _system->sceneRect();
	const Common::Point shape = Barmalei::Ani::currentSize(ani);
	const int centreX = ani->pivotX();
	const int centreY = ani->pivotY();
	const Common::Point far(centreX + shape.x / 2 - view.left, centreY + shape.y / 2);
	const Common::Point near(centreX - shape.x / 2 - view.left, centreY - shape.y / 2);

	if (!inside(frame, far.x, far.y) || !inside(frame, near.x, near.y))
		return false;

	const int halfX = (far.x - near.x) / 2;
	const int halfY = (far.y - near.y) / 2;
	const int depth = static_cast<int>(ani->_z);

	// the middle of the four edges: what is there must not be in front of the animal
	const Common::Point probes[4] = {
		Common::Point(near.x + halfX, near.y), Common::Point(near.x, near.y + halfY),
		Common::Point(far.x - halfX, far.y), Common::Point(far.x, far.y - halfY)
	};

	for (int i = 0; i < 4; i++) {
		const int id = _system->objectAtPoint(probes[i].x + view.left, probes[i].y + view.top);

		if (id == kScoringSpecies || !id)
			continue;

		if (static_cast<int>(_system->pictureObject(id)->_z) < depth)
			return false;
	}

	return true;
}

// Foto_ctor (1000D6E0)
Foto::Foto(GameSystem *system, const uint16 *scenes, const Common::SharedPtr<FotoData> &data) : MScene(system, scenes), _data(data) {
	_targetSound.reset(system->server()->loadWave("Fo_targ.wav", false));

	for (int i = 1; i <= 4; i++)
		ambient().add(Common::String::format("fo_%d.wav", i));

	ambient().setInterval(6, 30);
	ambient().enable(true);
}

Foto::~Foto() {
}

void Foto::handleMessage(const Message *message) {
	switch (message->_cmd) {
	case kMsgLoop:
		keepViewInRange();

		for (int i = 0; i < kZoneCount; i++) {
			if (_zones[i])
				_zones[i]->pulse();
		}

		// Foto_pulse (1000D980)
		if (frame() == 3)
			_system->hideCursor();

		_look->update(kNoMouse, kNoMouse);
		break;

	case kMsgSceneStart: {
		Barmalei::Scene *scene = _system->scene();
		PictureObject *first = scene->_pictureObjects[0];
		const int width = first->getFullSize().x;

		first->_flags |= 2;
		first->_flags &= ~4;

		// the view starts far from the left edge, the pictures repeat
		_period = width * MAX(1, 8192 / width);

		Common::Rect view = _system->sceneRect();

		view.translate(2 * _period, 0);
		_system->setSceneRect(view);
		_mouseX = kMiddleX;
		_mouseY = kMiddleY;
		initScene();
		break;
	}

	case kMsgSceneStop:
		freeScene();
		break;

	case kMsgLeftDown:
		leftButton();
		break;

	case kMsgMouseMove:
		_mouseX = message->_x;
		_mouseY = message->_y;
		break;

	case kMsgScroll:
		scroll();
		break;

	default:
		break;
	}
}

// Panorama_processMessage (100110F0): the scroll message
void Foto::scroll() {
	const int dx = static_cast<int>(static_cast<double>(_mouseX - kMiddleX) * 0.1f);

	_system->setScrollSpeed(MIN(ABS(dx * 4), 20));

	int dy = static_cast<int>(static_cast<double>(_mouseY - kMiddleY) * 4.0f);

	if (dy > kMiddleY) {
		dy = kMiddleY;
		_mouseY = static_cast<int>(kMiddleY / 4.0 + kMiddleY);
	}

	if (dy < -kMiddleY) {
		dy = -kMiddleY;
		_mouseY = static_cast<int>(kMiddleY - kMiddleY / 4.0);
	}

	Barmalei::Scene *scene = _system->scene();

	scene->_x = dx * 4;
	scene->_y = 0;

	const int x = _mouseX - dx;

	g_system->warpMouse(x, _mouseY);
	_pointer->keepPoint(x, kMiddleY + dy);
}

void Foto::keepViewInRange() {
	Common::Rect view = _system->sceneRect();
	int shift = 0;

	if (view.left > 3 * _period)
		shift = -_period;
	else if (view.left < _period)
		shift = _period;

	if (!shift)
		return;

	view.translate(shift, 0);
	_system->setSceneRect(view);

	for (int i = 0; i < kZoneCount; i++) {
		if (_zones[i])
			_zones[i]->shift(shift);
	}
}

// Foto_initScene (1000D9D0)
void Foto::initScene() {
	for (int i = 0; i < kZoneCount; i++) {
		const ActiveZoneRow &row = kActiveZoneRows[i];

		_zones[i].reset(new ActiveZone(_system, row._x1, row._y1, row._x2, row._y2, row._scale, row._chance, row._speed));
	}

	for (int i = 0; i < kZoneObjectCount; i++) {
		const ZoneObjectRow &row = kZoneObjectRows[i];

		_zones[row._zone]->addObject(row._ani, row._move, row._weight, row._scene);
	}

	if (_savedView != Common::Rect())
		_system->setSceneRect(_savedView);

	_pointer.reset(new Pointer(_system));
	_pointer->attach(_system->aniObject(kLensAni), kLensMove, kLensX, kLensY, _system->pictureObject(kLensPicture));
	_data->switchDone();
	_chosen = 0;
	_savedView = Common::Rect();
	_look.reset(new FotoLook(_system, _data.get(), 1));
	startBackSound("in_bkg3.wav");
}

// Foto_freeScene (1000DC80)
void Foto::freeScene() {
	_pointer->detach();
	_pointer.reset();

	for (int i = 0; i < kZoneCount; i++) {
		if (_zones[i]) {
			_zones[i]->freeObjects();
			_zones[i].reset();
		}
	}

	_data->prepareSwitch(_chosen);

	if (_chosen)
		_savedView = _system->sceneRect();
	else
		setFinish(5);

	_look.reset();
}

// Foto_leftButton (1000DDB0)
void Foto::leftButton() {
	const Common::Point point = _pointer->center();

	for (int i = 0; i < kZoneCount; i++) {
		if (!_zones[i] || !_zones[i]->checkPress(point.x, point.y))
			continue;

		_chosen = _zones[i]->active()->ani()->_id;

		if (_targetSound)
			_targetSound->play(false);

		setFinish(kActiveZoneRows[i]._exitCode);

		return;
	}
}

// FotoZone_ctor (1000FE40)
FotoZone::FotoZone(GameSystem *system, const uint16 *scenes, const Common::SharedPtr<FotoData> &data) : MScene(system, scenes), _data(data) {
	_clickSound.reset(system->server()->loadWave("Fo_click.wav", false));
	_okSound.reset(system->server()->loadWave("Fo_ok.wav", false));

	for (int i = 1; i <= 4; i++)
		ambient().add(Common::String::format("fo_%d.wav", i));

	ambient().setInterval(6, 30);
	ambient().enable(true);
}

FotoZone::~FotoZone() {
}

// FotoZone_processMessage (10010020)
void FotoZone::handleMessage(const Message *message) {
	switch (message->_cmd) {
	case kMsgLoop:
		_animal->pulse();

		if (_animal->status() == Animal::kGone)
			setFinish(1);

		if (_shoot)
			shoot();

		_look->update(mouseX(), mouseY());
		break;

	case kMsgSceneStart:
		startScene();
		break;

	case kMsgSceneStop:
		stopScene();
		break;

	case kMsgLeftDown:
		if (_clickSound)
			_clickSound->play(false);

		_shoot = true;
		_look->setMode(1);
		break;

	case kMsgScroll:
	case kMsgDummy:
		_look->update(mouseX(), mouseY());
		break;

	default:
		break;
	}
}

void FotoZone::shoot() {
	Photo *photo = _look->capture();
	const bool good = _look->isAnimalInFrame(_animal->ani());

	_data->add(photo, good);

	if (good && _okSound)
		_okSound->play(false);

	if (_data->count() == FotoData::kMaxPhotos)
		setFinish(5);

	_shoot = false;
	_look->setMode(0);
}

// FotoZone_startScene (10010250)
void FotoZone::startScene() {
	startBackSound("in_bkg3.wav");
	_data->switchDone();
	_animal.reset(new Animal(_system));
	_animal->generate(_data->species(), dataScene());
	_animal->start();
	_look.reset(new FotoLook(_system, _data.get(), 0));
	_look->centerCursor();
	_shoot = false;
}

// FotoZone_stopScene (10010380)
void FotoZone::stopScene() {
	_animal.reset();
	_look.reset();
	_data->prepareSwitch(0);
	vrtSetClipRect(0, 0, kScreenWidth, kScreenHeight);
	setFinish(_data->count() == FotoData::kMaxPhotos ? 5 : 4);
}

// FotoResult_ctor (1000F1B0)
FotoResult::FotoResult(GameSystem *system, const Common::SharedPtr<FotoData> &data) : ClientScene(system, 288), _data(data) {
}

Common::Point FotoResult::thumbPlace(uint index) {
	return Common::Point(kThumbOriginX + kThumbPitchX * (index % kColumns), kThumbOriginY + kThumbPitchY * (index / kColumns));
}

// FotoResult_processMessage (1000F2E0)
void FotoResult::handleMessage(const Message *message) {
	switch (message->_cmd) {
	case kMsgLoop:
		draw();
		break;

	case kMsgSceneStart:
		_data->switchDone();
		prepare();
		_hasSelection = false;
		_selection = 0;
		_system->restoreCursor();
		_exportEnabled = true;
		break;

	case kMsgSceneStop:
		finish();
		break;

	case kMsgLeftDown:
		leftButton();
		break;

	default:
		break;
	}
}

// FotoResult_prepare (1000FCE0)
void FotoResult::prepare() {
	for (uint i = 0; i < kThumbCount; i++) {
		const Common::Point place = thumbPlace(i);
		Photo *photo = _data->get(i);

		if (photo) {
			_system->putDibScaled(*photo, place.x, place.y, kThumbScale);
			_thumbs[i].reset(_system->grabScreenRect(place.x, place.y, place.x + kThumbWidth, place.y + kThumbHeight));
		} else {
			_system->core()->fillRect(0, place.x, place.y, place.x + kThumbWidth, place.y + kThumbHeight);
			_thumbs[i].reset();
		}
	}
}

// FotoResult_draw (1000F7F0)
void FotoResult::draw() {
	Core *core = _system->core();

	for (uint i = 0; i < kThumbCount; i++) {
		const Common::Point place = thumbPlace(i);
		const bool hover = mouseX() > place.x && mouseY() > place.y && mouseX() < place.x + kThumbWidth && mouseY() < place.y + kThumbHeight;
		const Photo *thumb = _thumbs[i].get();

		if (_data->good(i)) {
			core->setAlphaBlend(hover ? 0 : 1, hover ? 0 : 180);
		} else {
			core->setAlphaBlend(1, 180);
			core->fillRect(0, place.x, place.y, place.x + kThumbWidth, place.y + kThumbHeight);

			if (!thumb)
				continue;

			core->setAlphaBlend(1, hover ? 120 : 80);
		}

		// the original does not look for a missing picture of a good photo
		if (thumb)
			_system->putDib(*thumb, place.x, place.y);
	}

	core->setAlphaBlend(0, 0);

	if (!_hasSelection)
		return;

	const Photo *photo = _data->get(_selection);
	const int x = kMiddleX - photo->_width / 2;
	const int y = kMiddleY - photo->_height / 2;
	const Common::Rect box = exportRect();

	core->drawLine(kFrameColor, 0xFFFFFFFF, box.left, box.top, box.right, box.top);
	core->drawLine(kFrameColor, 0xFFFFFFFF, box.left, box.bottom, box.right, box.bottom);
	core->drawLine(kFrameColor, 0xFFFFFFFF, box.left, box.top, box.left, box.bottom);
	core->drawLine(kFrameColor, 0xFFFFFFFF, box.right, box.top, box.right, box.bottom);

	core->drawPicture(_system->pictureObject(619), x - 15, y);
	core->drawPicture(_system->pictureObject(620), x + photo->_width, y);
	core->drawPicture(_system->pictureObject(617), x - 15, y - 15);
	core->drawPicture(_system->pictureObject(618), x - 15, y + photo->_height);
	core->drawPicture(_system->pictureObject(621), x - 15, y + photo->_height + 18);

	TextFont *font = _system->font(kFontCompact);

	if (_exportEnabled)
		font->_info._color = inside(box, mouseX(), mouseY()) ? 31 : 0;
	else
		font->_info._color = 50712;

	font->_leftAlign = false;
	drawTextBox(core, *font, box, _system->server()->text("export_button").c_str());
	_system->putDib(*photo, x, y);
}

// FotoResult_processMessage (1000F2E0): the left button
void FotoResult::leftButton() {
	if (_exportEnabled && _hasSelection && inside(exportRect(), mouseX(), mouseY())) {
		exportPhoto();
		_exportEnabled = false;

		return;
	}

	if (_hasSelection) {
		_hasSelection = false;
	} else {
		for (uint i = 0; i < kThumbCount; i++) {
			const Common::Point place = thumbPlace(i);

			if (!_thumbs[i] || mouseX() <= place.x || mouseY() <= place.y || mouseX() >= place.x + kThumbWidth
			    || mouseY() >= place.y + kThumbHeight)
				continue;

			_selection = i;
			_hasSelection = true;
			_exportEnabled = true;
		}
	}

	if (inside(exitRect(), mouseX(), mouseY()))
		setFinish(1);
}

// the photo with 15 around it is written as a picture, no wallpaper is set (Desktop_setWallpaper)
void FotoResult::exportPhoto() {
	const Photo *photo = _data->get(_selection);
	const int x = kMiddleX - photo->_width / 2;
	const int y = kMiddleY - photo->_height / 2;
	Common::ScopedPtr<Photo> grab(_system->grabScreenRect(x - 15, y - 15, x + photo->_width + 15, y + photo->_height + 15));

	saveBitmap(*grab);
}

// FotoResult_finish (1000F750)
void FotoResult::finish() {
	int good = 0;

	for (uint i = 0; i < kThumbCount; i++) {
		_thumbs[i].reset();

		if (_data->good(i))
			good++;
	}

	setResult(good);
	_data->reset();
	_data->prepareSwitch(0);
}

} // End of namespace AniGames

} // End of namespace NGI

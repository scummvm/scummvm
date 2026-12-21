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



#ifndef NGI_ANIGAMES_CLIENT_FOTO_H
#define NGI_ANIGAMES_CLIENT_FOTO_H

#include "common/ptr.h"
#include "common/rect.h"

#include "ngi/adv/anigames/interface.h"
#include "ngi/adv/anigames/client/activezone.h"
#include "ngi/adv/anigames/client/animal.h"
#include "ngi/adv/anigames/client/gamesystem.h"
#include "ngi/adv/anigames/client/scene.h"

namespace NGI {

namespace AniGames {

/** FotoData (0xD0 bytes, ctor 1000DEE0): the chosen animal and the photos of the three scenes */
class FotoData {
public:
	enum {
		kMaxPhotos = 24
	};

	FotoData() {}

	/** FotoData_prepareSwitch (1000DFE0): the scene is left, the species is the one for the next */
	void prepareSwitch(uint16 species);
	/** FotoData_switchDone (1000E060) */
	void switchDone();
	/** FotoData_add (1000E0B0): the photo and whether the animal is in it */
	void add(Photo *photo, bool good);
	/** FotoData_get (1000E140): null for no photo */
	Photo *get(uint index) const;
	/** FotoData_reset (1000E190) */
	void reset();

	/** +0, +12 */
	uint16 species() const { return _species; }
	uint count() const { return _count; }
	bool good(uint index) const { return _good[index]; }

private:
	uint16 _species = 0;
	bool _switching = true;
	uint _count = 0;
	Common::SharedPtr<Photo> _photos[kMaxPhotos];
	bool _good[kMaxPhotos] = {};
};

/** FotoLook (0x28 bytes, ctor 1000E280): the viewfinder, its borders and the panel */
class FotoLook {
public:
	/** Mode 0 is the viewfinder of a zone scene, mode 1 shows the panel only */
	FotoLook(GameSystem *system, const FotoData *data, int mode);

	/** FotoLook_update (1000E510): the view follows the mouse, the frame and the panel are drawn */
	void update(int mouseX, int mouseY);
	/** FotoLook_centerCursor (1000E9F0) */
	void centerCursor();
	/** FotoLook_capture (1000EA70): the screen inside the viewfinder */
	Photo *capture();
	/** FotoLook_isAnimalInFrame (1000EB60) */
	bool isAnimalInFrame(AniObject *ani);
	void setMode(int mode) { _mode = mode; }

	/** The corner of the viewfinder on the screen */
	Common::Point corner() const { return Common::Point(_x, _y); }

private:
	/** FotoLook_drawBorders (1000E910) */
	void drawBorders(int x, int y);
	/** Digits_draw (10010520): the number in two digits */
	void drawDigits(int x, int y, uint number);

	GameSystem *_system;
	const FotoData *_data;
	int _mode;
	PictureObject *_frame = nullptr;
	PictureObject *_panel = nullptr;
	int _x = 0;
	int _y = 0;
};

/** Foto (0xA0 bytes, ctor 1000D6E0): the panorama with the animals, a click chooses one */
class Foto : public MScene {
public:
	enum {
		kZoneCount = 17
	};

	Foto(GameSystem *system, const uint16 *scenes, const Common::SharedPtr<FotoData> &data);
	~Foto() override;

	void handleMessage(const Message *message) override;

	ActiveZone *zone(uint index) const { return _zones[index].get(); }
	Pointer *pointer() const { return _pointer.get(); }
	/** The scene stops with the animals of a zone, +84 */
	uint16 chosen() const { return _chosen; }
	FotoLook *look() const { return _look.get(); }
	const FotoData &data() const { return *_data; }

private:
	/** Panorama_processMessage (100110F0) for the scroll */
	void scroll();
	/** Foto_initScene (1000D9D0) */
	void initScene();
	/** Foto_freeScene (1000DC80) */
	void freeScene();
	/** Foto_leftButton (1000DDB0) */
	void leftButton();
	/** The view stays inside the range of its 16 bit corners, the picture repeats */
	void keepViewInRange();

	Common::SharedPtr<FotoData> _data;
	int _mouseX = -10000;
	int _mouseY = -10000;
	Common::ScopedPtr<ActiveZone> _zones[kZoneCount];
	Common::ScopedPtr<Pointer> _pointer;
	uint16 _chosen = 0;
	/** The view of the panorama while a zone scene runs */
	Common::Rect _savedView;
	Common::ScopedPtr<FotoLook> _look;
	Common::ScopedPtr<ISound> _targetSound;
	/** The width of the picture times the count that keeps the corners in range */
	int _period = 0;
};

/** FotoZone (0x54 bytes, ctor 1000FE40): the scene of a species, one animal and the viewfinder */
class FotoZone : public MScene {
public:
	enum {
		kMaxPhotos = FotoData::kMaxPhotos
	};

	FotoZone(GameSystem *system, const uint16 *scenes, const Common::SharedPtr<FotoData> &data);
	~FotoZone() override;

	void handleMessage(const Message *message) override;

	Animal *animal() const { return _animal.get(); }
	FotoLook *look() const { return _look.get(); }
	const FotoData &data() const { return *_data; }

private:
	/** FotoZone_startScene (10010250) */
	void startScene();
	/** FotoZone_stopScene (10010380) */
	void stopScene();
	/** A photo is taken in the frame of the loop */
	void shoot();

	Common::SharedPtr<FotoData> _data;
	Common::ScopedPtr<Animal> _animal;
	Common::ScopedPtr<FotoLook> _look;
	bool _shoot = false;
	Common::ScopedPtr<ISound> _clickSound;
	Common::ScopedPtr<ISound> _okSound;
};

/** FotoResult (0xA4 bytes, ctor 1000F1B0): the photos of the hunt, one is written as a picture */
class FotoResult : public ClientScene {
public:
	enum {
		kColumns = 6,
		kThumbCount = FotoData::kMaxPhotos
	};

	FotoResult(GameSystem *system, const Common::SharedPtr<FotoData> &data);

	void handleMessage(const Message *message) override;

	/** The thumbnails and the state that the tests look at */
	const Photo *thumbnail(uint index) const { return _thumbs[index].get(); }
	bool hasSelection() const { return _hasSelection; }
	uint selection() const { return _selection; }
	bool exportEnabled() const { return _exportEnabled; }
	const FotoData &data() const { return *_data; }

	/** The place of the thumbnail on the screen */
	static Common::Point thumbPlace(uint index);

private:
	/** FotoResult_prepare (1000FCE0): the photos are drawn small and grabbed */
	void prepare();
	/** FotoResult_draw (1000F7F0) */
	void draw();
	/** FotoResult_finish (1000F750) */
	void finish();
	/** The left button, the part of 1000F2E0 */
	void leftButton();
	/** The selected photo and a frame of 15 around it is written as a picture */
	void exportPhoto();

	Common::SharedPtr<FotoData> _data;
	Common::SharedPtr<Photo> _thumbs[kThumbCount];
	uint _selection = 0;
	bool _hasSelection = false;
	bool _exportEnabled = false;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif

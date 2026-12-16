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
#include "ngi/adv/popovich/framework.h"
#include "ngi/scene.h"
#include "ngi/aw/lostpilots/framework.h"
#include "ngi/aw/vladimir/repository.h"

namespace NGI {

namespace Vladimir {

// ---- CMovement ----

CMovement::CMovement() {
}

// the Movement_ctorCopy2 (42D160) part of the two copies
CMovement::CMovement(Movement *src, AniObject *ani) : Movement(src, nullptr, -1, ani) {
}

CMovement::~CMovement() {
	freeTextures();
}

CMovement *CMovement::copyOf(CMovement *src, AniObject *ani) {
	CMovement *movement = new CMovement(src, ani);

	for (uint i = 0; i < src->_textures.size(); i++) {
		// guard: the original copies the texture without a test
		movement->_textures.push_back(src->_textures[i] ? new CDxTexture(*src->_textures[i]) : nullptr);
	}

	return movement;
}

CMovement *CMovement::fromMovement(Movement *src, AniObject *ani) {
	CMovement *movement = new CMovement(src, ani);

	for (uint i = 0; i < movement->_phases.size(); i++) {
		Texture *texture = movement->_phases[i]->getTexture();

		texture->makeOwnPixelData();
		movement->_textures.push_back(new CDxTexture(texture));
	}

	return movement;
}

void CMovement::draw(bool flipFlag, int angle, double scale, int mode) {
	if (_textures.empty())
		return;

	// guard: the original reads the texture of the frame without a test
	if (_curFrame < 0 || _curFrame >= (int)_textures.size() || !_textures[_curFrame])
		return;

	const Common::Point anchor = getCurrDynamicPhaseXY();
	const int x = _x - anchor.x;
	const int y = _y - anchor.y;

	_textures[_curFrame]->draw(x, y);
}

void CMovement::freeTextures() {
	for (uint i = 0; i < _textures.size(); i++)
		delete _textures[i];

	_textures.clear();
}

void CMovement::makeTextures() {
	freeTextures();

	for (uint i = 0; i < _phases.size(); i++)
		_textures.push_back(new CDxTexture(_phases[i]->getTexture()));
}

// ---- CStatics ----

CStatics::CStatics() : _dxTexture(nullptr) {
}

// the Statics_ctorCopy (42C920) part of the two copies
CStatics::CStatics(Statics *src) : Statics(src, false), _dxTexture(nullptr) {
}

CStatics::~CStatics() {
	freeTexture();
}

CStatics *CStatics::copyOf(Statics *src) {
	CStatics *statics = new CStatics(src);
	const CStatics *wrapped = dynamic_cast<CStatics *>(src);

	// guard: the original copies the texture without a test
	if (wrapped && wrapped->_dxTexture)
		statics->_dxTexture = new CDxTexture(*wrapped->_dxTexture);

	return statics;
}

CStatics *CStatics::fromStatics(Statics *src) {
	CStatics *statics = new CStatics(src);

	statics->getTexture()->makeOwnPixelData();
	statics->_dxTexture = new CDxTexture(statics->getTexture());

	return statics;
}

void CStatics::render(int x, int y, int style, int angle) {
	if (_dxTexture)
		_dxTexture->draw(x, y);
}

void CStatics::freeTexture() {
	delete _dxTexture;
	_dxTexture = nullptr;
}

void CStatics::makeTexture() {
	freeTexture();

	_dxTexture = new CDxTexture(getTexture());
}

// ---- the animations of a repository ----

// AniObject_wrapMovements (4A16B0): the replaced statics go at the end, after the movements
void wrapMovements(AniObject *ani) {
	Common::Array<Statics *> replaced;

	for (uint i = 0; i < ani->_staticsList.size(); i++) {
		Statics *statics = ani->_staticsList[i];
		CStatics *wrapped = dynamic_cast<CStatics *>(statics);

		if (wrapped) {
			if (!wrapped->_dxTexture)
				wrapped->makeTexture();
		} else {
			ani->_staticsList[i] = CStatics::fromStatics(statics);
			replaced.push_back(statics);
		}
	}

	for (uint i = 0; i < ani->_movements.size(); i++) {
		Movement *movement = ani->_movements[i];
		CMovement *wrapped = dynamic_cast<CMovement *>(movement);

		if (wrapped) {
			if (wrapped->_textures.empty() || !wrapped->_textures[0])
				wrapped->makeTextures();
		} else {
			ani->_movements[i] = CMovement::fromMovement(movement, ani);
			delete movement;
		}
	}

	while (!replaced.empty())
		delete replaced.remove_at(replaced.size() - 1);
}

// AniObject_copyWrappedMovements (4A1830)
void copyWrappedMovements(AniObject *src, AniObject *dest) {
	if (src->_movements.empty() || !dynamic_cast<CMovement *>(src->_movements[0]))
		return;

	for (uint i = 0; i < dest->_movements.size(); i++)
		delete dest->_movements[i];

	for (uint i = 0; i < dest->_staticsList.size(); i++)
		delete dest->_staticsList[i];

	dest->_movements.clear();
	dest->_staticsList.clear();

	for (uint i = 0; i < src->_staticsList.size(); i++)
		dest->_staticsList.push_back(CStatics::copyOf(src->_staticsList[i]));

	for (uint i = 0; i < src->_movements.size(); i++) {
		// guard: the original takes every movement of the source for a CMovement
		CMovement *movement = dynamic_cast<CMovement *>(src->_movements[i]);

		dest->_movements.push_back(movement ? CMovement::copyOf(movement, dest) : new Movement(src->_movements[i], nullptr, -1, dest));
	}
}

// AniObject_releaseWrappedMovements (4A1990)
void releaseWrappedMovements(AniObject *ani, int make) {
	// guard: the original reads the first movement without a test
	if (!ani || ani->_movements.empty() || !dynamic_cast<CMovement *>(ani->_movements[0]))
		return;

	for (uint i = 0; i < ani->_movements.size(); i++) {
		CMovement *movement = dynamic_cast<CMovement *>(ani->_movements[i]);

		// guard: the original takes every movement for a CMovement
		if (!movement)
			continue;

		if (make)
			movement->makeTextures();
		else
			movement->freeTextures();
	}

	for (uint i = 0; i < ani->_staticsList.size(); i++) {
		CStatics *statics = dynamic_cast<CStatics *>(ani->_staticsList[i]);

		// guard: the original takes every statics for a CStatics
		if (!statics)
			continue;

		if (make)
			statics->makeTexture();
		else
			statics->freeTexture();
	}
}

// Repository_createAniObject (4A1DD0)
AniObject *repositoryCreateAniObject(Lostpilots::CRepository *repo, int id, int noWrap) {
	AniObject *source = repo->findAniObject(id);

	if (!source)
		return nullptr;

	source->loadMovements();

	if (!noWrap)
		wrapMovements(source);

	AniObject *ani = new AniObject(source);

	if (!noWrap)
		copyWrappedMovements(source, ani);

	ani->setFlags(ani->_flags | 4);

	if (!ani->_staticsList.empty())
		ani->_staticsId = static_cast<uint16>(ani->_staticsList[0]->_id);

	return ani;
}

// Repository_unloadAniObject (4A1EA0)
int repositoryUnloadAniObject(Lostpilots::CRepository *repo, int id, int noWrap) {
	AniObject *ani = repo->findAniObject(id);

	if (!ani)
		return 0;

	ani->unloadMovements();

	if (!noWrap)
		releaseWrappedMovements(ani, 0);

	return 1;
}

// Repository_releaseWrappedMovements (4A2280)
void repositoryReleaseWrappedMovements(Lostpilots::CRepository *repo, int make) {
	if (!repo->_scene)
		return;

	for (uint i = 0; i < repo->_scene->_aniObjects.size(); i++)
		releaseWrappedMovements(repo->_scene->_aniObjects[i], make);
}

} // End of namespace Vladimir

} // End of namespace NGI

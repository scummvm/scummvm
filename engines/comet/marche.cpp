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

#include "comet/comet.h"
#include "comet/pak.h"

#include "comet/animation.h"
#include "common/memstream.h"

namespace Comet {

int CometEngine::findMarcheItem(int marcheNumber, int fileIndex) {
	for (int i = 0; i < 20; i++) {
		if (_marcheItems[i].marcheNumber == marcheNumber && _marcheItems[i].fileIndex == fileIndex) {
			return i;
		}
	}
	return -1;
}

int CometEngine::findFreeMarcheSlot() {
	for (int i = 0; i < 20; i++) {
		if (_marcheItems[i].anim == NULL) {
			return i;
		}
	}
	return -1;
}

bool CometEngine::isMarcheLoaded(int marcheIndex) {
	for (int i = 0; i < 11; i++) {
		if (_sceneObjects[i].marcheIndex == marcheIndex && _sceneObjects[i].life != 0)
			return true;
	}
	return false;
}

void CometEngine::clearMarcheByIndex(int marcheIndex) {
	for (int i = 1; i < 11; i++) {
		if (_sceneObjects[i].marcheIndex == marcheIndex) {
			_sceneObjects[i].marcheIndex = -1;
			_sceneObjects[i].life = 0;
		}
	}
}

Animation *CometEngine::loadMarcheData(const char *pakFilename, int fileIndex) {

	debug(0, "CometEngine::loadMarcheData([%s], %d)", pakFilename, fileIndex);

	Animation *animation = new Animation();

	byte *buffer = loadFromPak(pakFilename, fileIndex);
	int size = getPakSize(pakFilename, fileIndex);
	Common::MemoryReadStream *stream = new Common::MemoryReadStream(buffer, size);
	animation->load(*stream, size);
	delete stream;

	free(buffer);

	debug(0, "CometEngine::loadMarcheData([%s], %d) ok", pakFilename, fileIndex);

	return animation;

}

Animation *CometEngine::getMarcheAnim(int marcheNumber) {
	switch (marcheNumber) {
	case 1:
		return _heroSprite;
	case 2:
		return _sceneObjectsSprite;
	//case 3: //TODO??? returns NULL var
	default:
		warning("CometEngine::getMarcheAnim() Invalid marcheNumber (%d)", marcheNumber);
		return NULL;
	}
}

void CometEngine::freeAllMarche() {
	for (int i = 0; i < 20; i++) {
		if (_marcheItems[i].anim && _marcheItems[i].marcheNumber == 0 && !isMarcheLoaded(i)) {
			clearMarcheByIndex(i);
			delete _marcheItems[i].anim;
			_marcheItems[i].anim = NULL;
		}
	}
}

void CometEngine::freeMarche() {
	for (int i = 0; i < 20; i++) {
		if (_marcheItems[i].anim && _marcheItems[i].marcheNumber == 0 && _sceneObjects[0].marcheIndex != i) {
			clearMarcheByIndex(i);
			delete _marcheItems[i].anim;
			_marcheItems[i].anim = NULL;
		}
	}
}

int CometEngine::loadMarche(int marcheNumber, int fileIndex) {

	int marcheIndex = findMarcheItem(marcheNumber, fileIndex);

	if (marcheIndex == -1) {
		marcheIndex = findFreeMarcheSlot();
		if (marcheIndex == -1) {
			freeAllMarche();
			marcheIndex = findFreeMarcheSlot();
		}
	}

	_marcheItems[marcheIndex].marcheNumber = marcheNumber;
	_marcheItems[marcheIndex].fileIndex = fileIndex;

	// Possible workaround for the memory leak bug
	#if 0
	if (/*_marcheItems[marcheIndex].marcheNumber == 0 && */_marcheItems[marcheIndex].anim) {
		//warning("CometEngine::freeMarche() _marcheItems[%d].anim not NULL", marcheIndex);
		delete _marcheItems[marcheIndex].anim;
		_marcheItems[marcheIndex].anim = NULL;
	}
	#endif

	if (marcheNumber != 0) {
		_marcheItems[marcheIndex].anim = getMarcheAnim(marcheNumber);
	} else if (_marcheItems[marcheIndex].anim == NULL) {
		_marcheItems[marcheIndex].anim = loadMarcheData(AName, fileIndex);
	}

	return marcheIndex;

}

void CometEngine::freeMarcheAnims() {
	for (int i = 0; i < 20; i++) {
		if (_marcheItems[i].anim && _marcheItems[i].marcheNumber == 0) {
			delete _marcheItems[i].anim;
			_marcheItems[i].anim = NULL;
		}
	}
	loadAllMarche();
}

void CometEngine::loadAllMarche() {
	for (int i = 0; i < 20; i++) {
		// In original but odd: if (_marcheItems[i].marcheNumber == 0 && _marcheItems[i].anim != NULL) {
		if (_marcheItems[i].marcheNumber == 0 && _marcheItems[i].fileIndex != -1) {
			delete _marcheItems[i].anim;
			_marcheItems[i].anim = loadMarcheData(AName, _marcheItems[i].fileIndex);
		} else {
			_marcheItems[i].anim = getMarcheAnim(_marcheItems[i].marcheNumber);
		}
	}
}

void CometEngine::unloadSceneObjectSprite(SceneObject *sceneObject) {
	if (sceneObject->marcheIndex != -1) {
		MarcheItem *marche = &_marcheItems[sceneObject->marcheIndex];
		if (marche->anim && marche->marcheNumber == 0 && !isMarcheLoaded(sceneObject->marcheIndex)) {
			clearMarcheByIndex(sceneObject->marcheIndex);
			delete marche->anim;
			marche->anim = NULL;
		}
	}
}

} // End of namespace Comet

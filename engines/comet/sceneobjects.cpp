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
#include "comet/anim.h"

namespace Comet {

/* SceneObject */

void CometEngine::sceneObjectInit(int itemIndex, int marcheIndex) {

    SceneObject *sceneObject = &_sceneObjects[itemIndex];
    
    memset(sceneObject, 0, sizeof(SceneObject));

    sceneObject->directionAdd = 4;
    sceneObject->direction = 1;
    sceneObjectSetDirectionAdd(sceneObject, 0);
    sceneObjectSetAnimNumber(sceneObject, 0);
    sceneObject->marcheIndex = marcheIndex;
    
    sceneObject->deltaX = 4;
    sceneObject->deltaY = 2;
    sceneObject->flag2 = 0;
    sceneObject->x6 = 319;
    sceneObject->y6 = 199;
    sceneObject->visible = true;
    sceneObject->textX = -1;
    sceneObject->textY = -1;
    sceneObject->animSubIndex2 = -1;

    if (itemIndex == 0)
        sceneObject->color = 21;
    else
        sceneObject->flag = 10;

}

void CometEngine::sceneObjectSetDirection(SceneObject *sceneObject, int direction) {
    if (sceneObject->direction != direction && direction != 0 && sceneObject->directionChanged != 2) {
        sceneObject->direction = direction;
        sceneObject->directionChanged = 1;
    }
}

void CometEngine::sceneObjectSetDirectionAdd(SceneObject *sceneObject, int directionAdd) {
    if (sceneObject->directionAdd != directionAdd && sceneObject->directionChanged != 2) {
        sceneObject->directionAdd = directionAdd;
        sceneObject->directionChanged = 1;
    }
}

void CometEngine::sceneObjectSetAnimNumber(SceneObject *sceneObject, int index) {

    if (sceneObject->marcheIndex != -1) {
        byte *sec2 = _marcheItems[sceneObject->marcheIndex].anim->getSubSection(2, index);
        //TODO: make a method in Anim that returns this?
        sceneObject->animFrameCount = sec2[1];
    } else {
        sceneObject->animFrameCount = 0;
    }
    sceneObject->animFrameIndex = 0;
    sceneObject->animIndex = index;
    sceneObject->animSubIndex2 = -1;
}

void CometEngine::sceneObjectResetDirectionAdd(SceneObject *sceneObject) {
    sceneObject->walkStatus = 0;
    sceneObjectSetDirectionAdd(sceneObject, 0);
}

void CometEngine::sceneObjectCalcDirection(SceneObject *sceneObject) {

	int deltaX, deltaY, direction, flags;
	
	flags = sceneObject->walkStatus & 3;
	deltaX = sceneObject->x2 - sceneObject->x;
	deltaY = sceneObject->y2 - sceneObject->y;
	direction = sceneObject->direction;

	if (flags == 1 || (flags == 0 && (abs(deltaX) > abs(deltaY)))) {
	    if (deltaX > 0)
	        direction = 2;
		else if (deltaX < 0)
		    direction = 4;
	} else if (flags == 2 || (flags == 0 && (abs(deltaY) > abs(deltaX)))) {
	    if (deltaY > 0)
	        direction = 3;
		else if (deltaY < 0)
		    direction = 1;
	}

    sceneObjectSetDirection(sceneObject, direction);

}

void CometEngine::sceneObjectGetXY1(SceneObject *sceneObject, int &x, int &y) {
    switch (sceneObject->direction) {
    case 1:
        if (sceneObject->y2 > y)
            y = sceneObject->y2;
        break;
    case 2:
        if (sceneObject->x2 < x)
            x = sceneObject->x2;
        break;
    case 3:
        if (sceneObject->y2 < y)
            y = sceneObject->y2;
        break;
    case 4:
        if (sceneObject->x2 > x)
            x = sceneObject->x2;
        break;
    }
}

void CometEngine::sceneObjectSetXY(int index, int x, int y) {
    SceneObject *sceneObject = getSceneObject(index);
    sceneObject->x = x;
    sceneObject->y = y;
    sceneObject->value6 = 0;
    sceneObject->walkStatus = 0;
}

void CometEngine::sceneObjectUpdateFlag(SceneObject *sceneObject, int flag) {
    sceneObject->flag = MAX(0, sceneObject->flag - flag);
}

void CometEngine::sceneObjectUpdateXYFlags(SceneObject *sceneObject) {
    if ((sceneObject->walkStatus & 3) && !(sceneObject->walkStatus & 4)) {
        sceneObject->x3 = sceneObject->x2;
        sceneObject->y3 = sceneObject->y2;
        sceneObject->walkStatus |= 4;
    }
}

bool CometEngine::sceneObjectUpdateDirection2(int objectIndex, int x, int y) {

    SceneObject *sceneObject = getSceneObject(objectIndex);
    
    debug("SceneObject.value5 = %d", sceneObject->value5);
    
    if (sceneObject->value5 != 8) {
    	debug("## SceneObject.objectIndex = %d", objectIndex);
        rect_sub_CC94(x, y, sceneObject->deltaX, sceneObject->deltaY);
	}
        
	debug("CometEngine::sceneObjectUpdateDirection2()  sceneObject->x = %d, sceneObject->y = %d, x = %d, y = %d", sceneObject->x, sceneObject->y, x, y);
        
	int compareFlags = comparePointXY(sceneObject->x, sceneObject->y, x, y);
	
	if (compareFlags == 3)
	    return false;

    sceneObjectUpdateXYFlags(sceneObject);

    sceneObject->x2 = x;
    sceneObject->y2 = y;

    if (compareFlags == 0) {
        if (sceneObject->walkStatus & 3) {
            sceneObject->walkStatus ^= 3;
		} else {
            sceneObject->walkStatus |= (randomValue(2) + 1);
		}
	} else {
	    sceneObject->walkStatus &= 0xFFFC;
	    sceneObject->walkStatus |= (compareFlags ^ 3);
	}

 	sceneObjectSetDirectionAdd(sceneObject, 4);
 	sceneObjectCalcDirection(sceneObject);

    return true;

}

SceneObject *CometEngine::getSceneObject(int index) {
    return &_sceneObjects[index];
}

/* SceneObjects */

void CometEngine::sceneObjectsResetFlags() {
    for (int i = 1; i < 11; i++) {
        _sceneObjects[i].flag = 0;
    }
}

} // End of namespace Comet

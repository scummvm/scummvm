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
#include "comet/font.h"
#include "comet/anim.h"
#include "comet/pak.h"

#include "audio/decoders/voc.h"
#include "common/stream.h"

#include "graphics/surface.h"
#include "graphics/primitives.h"
#include "common/memstream.h"
#include "graphics/paletteman.h"
#include "audio/decoders/raw.h"

namespace Comet {

void plotProc(int x, int y, int color, void *data);

class PlotPrimitives : public Graphics::Primitives {
public:
	PlotPrimitives(void (*plot)(int, int, int, void *)) : _plot(plot) {}
	void drawPoint(int x, int y, uint32 color, void *data) override {
		_plot(x, y, color, data);
	}
private:
	void (*_plot)(int, int, int, void *);
};

static void drawPlotLine(int x1, int y1, int x2, int y2, int color, void (*plot)(int, int, int, void *), void *data) {
	PlotPrimitives(plot).drawLine(x1, y1, x2, y2, color, data);
}

// TODO: Move a lot of stuff to own classes

int *CometEngine::gfxPrimitivesPolyInts = NULL;
int CometEngine::gfxPrimitivesPolyAllocated = 0;

void CometEngine::drawRect(int x1, int y1, int x2, int y2, byte color) {
}

void CometEngine::drawLine(int x1, int y1, int x2, int y2, byte color) {
}

void drawDottedLinePlotProc(int x, int y, int color, void *data = NULL) {
	// FIXME: Fix this messy stuff
    CometEngine *engine = (CometEngine*)data;
    if (x >= 0 && x < 320 && y >= 0 && y < 200) {
        engine->_dotFlag++;
        if (engine->_dotFlag & 2)
            engine->getScreen()[x + y * 320] = color;
    }
}

void CometEngine::drawDottedLine(int x1, int y1, int x2, int y2, int color) {
	// FIXME: (see drawDottedLinePlotProc above)
    _dotFlag = 1;
    drawPlotLine(x1, y1, x2, y2, color, drawDottedLinePlotProc, (void*)this);
}

int CometEngine::comparePointXY(int x, int y, int x2, int y2) {
    int flags = 0;
    if (x == x2)
        flags |= 1;
    if (y == y2)
        flags |= 2;
    return flags;
}

void CometEngine::calcRect01(Common::Rect &rect, int delta1, int delta2) {

    int x = _sceneObjects[0].x - _sceneObjects[0].deltaX - 8;
    int y = _sceneObjects[0].y - _sceneObjects[0].deltaY - 8;
    int x2 = _sceneObjects[0].x + _sceneObjects[0].deltaX + 8;
    int y2 = _sceneObjects[0].y + 8;

    switch (_sceneObjects[0].direction) {
    case 1:
        y -= delta2;
        y2 -= 20;
        x -= delta1;
        x2 += delta1;
        break;
    case 2:
        x2 += delta2;
        x += 25;
        y -= 32;
        break;
    case 3:
        y2 += delta2;
        y += 20;
        break;
    case 4:
        x -= delta2;
        x2 -= 25;
        y -= 32;
        break;
    }

    rect.left = MAX(x, 0);
	rect.top = MAX(y, 0);
    rect.right = MIN(x2, 319);
	rect.bottom = MIN(y2, 199);

}

int CometEngine::calcDirection(int x1, int y1, int x2, int y2) {

    int deltaX = (x2 - x1) / 2;
    int deltaY = y2 - y1;
    
    if (abs(deltaX) <= abs(deltaY)) {
        if (deltaX <= 0)
            return kDirectionLeft;
        else
            return kDirectionRight;
    } else {
        if (deltaY <= 0)
            return kDirectionUp;
        else
            return kDirectionDown;
    }

}

void CometEngine::drawLines() {
    for (int i = 0; i < _linesArray.size(); i++) {
        if (_linesArray[i].directionIndex == 3) {
            fillRect(_linesArray[i].x, 198, _linesArray[i].x2, 199, 120);
            hLine(_linesArray[i].x + 1, 199, _linesArray[i].x2 - 2, 127);
        }
    }
}

/* Scene */

void CometEngine::initSceneBackground() {
	
	memset(_workScreen, 0, 64320);
	
	loadSceneBackground();
	loadStaticObjects();
	
	memcpy(_workScreen, _sceneBackground, 64000);
	drawSceneForeground();
	memcpy(_sceneBackground, _workScreen, 64000);

	/*TODO
	if (screenCopyFlag != 0)
	    screen_c_1();
	*/
	
	if (!_loadingGameFlag)
	    initStaticObjectRects();
	
}

void CometEngine::initPoints(byte *data) {
    byte count = *data++;
    _pointsArray.clear();
    while (count--) {
        int x = (*data++) * 2;
        int y = *data++;
		_pointsArray.push_back(Common::Point(x, y));
	}
	initPointsArray2();
}

void CometEngine::initLines(byte *data) {
    byte count = *data++;
    _linesArray.clear();
	while (count--) {
    	LineItem lineItem;
    	lineItem.directionIndex = *data++;
    	lineItem.fileNumber = *data++;
    	lineItem.scriptNumber = *data++;
    	lineItem.x = (*data++) * 2;
		lineItem.x2 = (*data++) * 2;
        _linesArray.push_back(lineItem);
    }
}

void CometEngine::addBlockingRect(int x, int y, int x2, int y2) {
    _blockingRects.push_back(Common::Rect(x * 2, y, x2 * 2, y2));
}

void CometEngine::loadSceneBackground() {
    loadPakToPtr(DName, _backgroundFileIndex, _sceneBackground);
}

void CometEngine::loadStaticObjects() {
	if (!_staticObjects)
		_staticObjects = new Anim(this);
    _staticObjects->load(DName, _backgroundFileIndex + 1);
}

void CometEngine::drawSceneForeground() {
	byte *sec0 = _staticObjects->getSubSection(0, 0);
	if (sec0[1] != 0) {
	    _staticObjects->runSeq1(0, 0, 0);
	}
}

/* Graphics */

void plotProc(int x, int y, int color, void *data) {
    if (x >= 0 && x < 320 && y >= 0 && y < 200)
        ((byte*)data)[x + y * 320] = color;
}

void CometEngine::hLine(int x, int y, int x2, uint32 color) {
	// Clipping
	if (y < 0 || y >= 200)
		return;

	if (x2 < x)
		SWAP(x2, x);

	if (x < 0)
		x = 0;
	if (x2 >= 320)
		x2 = 320 - 1;

    byte *ptr = getScreen() + x + y * 320;
	if (x2 >= x)
		memset(ptr, color, x2-x+1);

}

void CometEngine::vLine(int x, int y, int y2, byte color) {
	// Clipping
	if (x < 0 || x >= 320)
		return;

	if (y2 < y)
		SWAP(y2, y);

	if (y < 0)
		y = 0;
	if (y2 >= 200)
		y2 = 200 - 1;

    byte *ptr = getScreen() + x + y * 320;
	while (y++ <= y2) {
		*ptr = (byte)color;
		ptr += 320;
	}

}

void CometEngine::fillRect(int x1, int y1, int x2, int y2, byte color) {

    if (x1 < 0) x1 = 0;
    else if (x1 >= 320) x1 = 319;
    if (x2 < 0) x2 = 0;
    else if (x2 >= 320) x2 = 319;
    if (y1 < 0) y1 = 0;
    else if (y1 >= 200) y1 = 199;

	if (x2 < x1)
		SWAP(x2, x1);

	if (y2 < y1)
		SWAP(y2, y1);

	int width = x2 - x1;
	int height = y2 - y1 + 1;

    byte *ptr = getScreen() + x1 + y1 * 320;
	while (height--) {
		memset(ptr, color, width);
		ptr += 320;
	}

}

void CometEngine::frameRect(int x1, int y1, int x2, int y2, byte color) {
	hLine(x1, y1, x2-1, color);
	hLine(x1, y2-1, x2-1, color);
	vLine(x1, y1, y2-1, color);
	vLine(x2-1, y1, y2-1, color);
}

int gfxPrimitivesCompareInt(const void *a, const void *b)
{
    return (*(const int *) a) - (*(const int *) b);
}

void CometEngine::filledPolygonColor(PointArray &poly, byte color) {
    int i, y, xa, xb, miny, maxy;
    int x1, y1, x2, y2;
    int ind1, ind2;
    int ints;

    /* Sanity check */
    if (poly.size() < 3)
    	return;

    /* Allocate temp array, only grow array */
    if (!gfxPrimitivesPolyAllocated) {
	   gfxPrimitivesPolyInts = (int*)malloc(sizeof(int) * poly.size());
	   gfxPrimitivesPolyAllocated = poly.size();
    } else {
        if (gfxPrimitivesPolyAllocated < poly.size()) {
            gfxPrimitivesPolyInts = (int*)realloc(gfxPrimitivesPolyInts, sizeof(int) * poly.size());
	       gfxPrimitivesPolyAllocated = poly.size();
	    }
    }

    /* Determine Y maxima */
    miny = poly[0].y;
    maxy = poly[0].y;
    for (i = 1; i < poly.size(); i++) {
        if (poly[i].y < miny) {
            miny = poly[i].y;
        } else if (poly[i].y > maxy) {
            maxy = poly[i].y;
        }
    }

    /* Draw, scanning y */

    for (y = miny; y <= maxy; y++) {

    	ints = 0;

    	for (i = 0; i < poly.size(); i++) {
            if (!i) {
        		ind1 = poly.size() - 1;
        		ind2 = 0;
    	    } else {
        		ind1 = i - 1;
        		ind2 = i;
    	    }
    	    y1 = poly[ind1].y;
    	    y2 = poly[ind2].y;
    	    if (y1 < y2) {
        		x1 = poly[ind1].x;
        		x2 = poly[ind2].x;
    	    } else if (y1 > y2) {
        		y2 = poly[ind1].y;
        		y1 = poly[ind2].y;
        		x2 = poly[ind1].x;
        		x1 = poly[ind2].x;
    	    } else {
                continue;
    	    }

    	    if ( (y >= y1 && y < y2) || (y == maxy && y > y1 && y <= y2) ) {
                gfxPrimitivesPolyInts[ints++] = ((65536 * (y - y1)) / (y2 - y1)) * (x2 - x1) + (65536 * x1);
    	    }

    	}

    	qsort(gfxPrimitivesPolyInts, ints, sizeof(int), gfxPrimitivesCompareInt);

    	for (i = 0; i < ints; i += 2) {
    	    xa = gfxPrimitivesPolyInts[i] + 1;
    	    xa = (xa >> 16) + ((xa & 32768) >> 15);
    	    xb = gfxPrimitivesPolyInts[i+1] - 1;
    	    xb = (xb >> 16) + ((xb & 32768) >> 15);
    	    hLine(xa, y, xb, color);
    	}

    }

}

byte *CometEngine::getScreen() {
    return _workScreen;
}

void CometEngine::initAndLoadGlobalData() {

	//TODO: cbFileOpenPtr = NULL;

	_font = new Font();
	_font->load("RES.PAK", 0);

    _bulleVa2 = new Anim(this);
    _bulleVa2->load("RES.PAK", 1);

    _marche0Va2 = new Anim(this);
    _marche0Va2->load("RES.PAK", 2);

    _objectsVa2 = new Anim(this);
    _objectsVa2->load("RES.PAK", 4);

	_ctuPal = loadFromPak("RES.PAK", 5);
	_flashbakPal = loadFromPak("RES.PAK", 6);
	_cdintroPal = loadFromPak("RES.PAK", 7);
	_pali0Pal = loadFromPak("RES.PAK", 8);

    _cursorVa2 = new Anim(this);
    _cursorVa2->load("RES.PAK", 9);

    _iconeVa2 = new Anim(this);
    _iconeVa2->load("RES.PAK", 3);
    
    _font->setColor(0);

	//TODO: seg001:0758 Mouse cursor stuff...
	
	_paletteBuffer = new byte[768];
	memcpy(_paletteBuffer, _ctuPal, 768);
	
	initData();

    loadGlobalTextData();
	
	//TODO...

	setFileAndScriptNumber(_startupFileNumber, _startupScriptNumber);
	
}

void CometEngine::loadGlobalTextData() {
    _textFlag2 = false;
    _narOkFlag = false;
    loadTextData(_textBuffer2, 0, 1000);
    loadTextData(_textBuffer3, 1, 2200);
}

void CometEngine::initData() {

    _workScreen = new byte[64320];

    _sceneBackground = new byte[72000];
    _scratchBuffer = _sceneBackground + 64000;
    _scriptData = new byte[3000];
    _textBuffer1 = new byte[1000];
    _textBuffer2 = new byte[1000];
    _textBuffer3 = new byte[2200];
    _palette = new byte[768];

	memcpy(_palette, _ctuPal, 768);
	
	memset(_scriptVars2, 0, sizeof(_scriptVars2));
	memset(_scriptVars3, 0, sizeof(_scriptVars3));

	_font->setColor(19);
	resetHeroDirectionChanged();
	
	_currentFileNumber = 0;
	_scriptNumber = 0;
	
	_pointsArray.clear();
	_pointsArray.push_back(Common::Point(0, 100));
	_pointsArray.push_back(Common::Point(319, 100));
	initPointsArray2();
	
	resetVars();
	
	sceneObjectsResetFlags();

	sceneObjectInit(0, loadMarche(1, 0));

	sceneObjectSetXY(0, 160, 190);
	_sceneObjects[0].flag = 99;

}

void CometEngine::setFileAndScriptNumber(int fileNumber, int scriptNumber) {

	_fileNumber = fileNumber;
	_scriptNumber = scriptNumber;
	
	//printf("CometEngine::setFileAndScriptNumber(%d, %d)\n", fileNumber, scriptNumber);
	
	//FIXME
	Common::sprintf_s(AName, "A%d%d.PAK", _fileNumber / 10, _fileNumber % 10);
	Common::sprintf_s(DName, "D%d%d.PAK", _fileNumber / 10, _fileNumber % 10);
	Common::sprintf_s(RName, "R%d%d.CC4", _fileNumber / 10, _fileNumber % 10);
	
	debug("AName = %s; DName = %s; RName = %s", AName, DName, RName);
	
}

void CometEngine::updateGame() {

    _gameLoopCounter++;
    _textColorFlag++;

	if (_fileNumber != _currentFileNumber)
	    updateFileNumber();

	if (_scriptNumber != _currentScriptNumber)
		updateScriptNumber();

	memcpy(_workScreen, _sceneBackground, 64000);
    
    if (_cmdLook)
        updateSub03(true);

    if (_cmdGet)
        updateSub02();

	handleInput();
	runAllScripts();
	
	if (_needToLoadSavegameFlag)
	    return;
	    
    drawLines();
    
    sceneObjectsUpdate01();
    sceneObjectsUpdate02();
    
    updateStaticObjects();

    sceneObjectsUpdate03();

	updateSub03(false);

	drawSceneAnims();

	if (_talkieMode == 0)
	    updateTextDialog();

	if (_talkieMode == 1 && (_textFlag2 || _flag03))
	    updateText();
	if (_dialogRunning)
	    updateDialog();

    updateTalkAnims();

    if (_talkieMode == 2 || _flag03)
        updateText();
	if (_dialogRunning)
	    updateDialog();
	    
    updateTalkAnims();
    
    /*TODO:
    if (_scriptVars2[11] < 100 && _scriptVars2[10] == 1)
        drawTextIllsmouth();
	*/

	/* begin DEBUG rectangles */
	for (int i = 0; i < _blockingRects.size(); i++)
	    fillRect(_blockingRects[i].left, _blockingRects[i].top, _blockingRects[i].right, _blockingRects[i].bottom, 120);
	fillRect(_sceneObjects[0].x - _sceneObjects[0].deltaX, _sceneObjects[0].y - _sceneObjects[0].deltaY,
		_sceneObjects[0].x + _sceneObjects[0].deltaX, _sceneObjects[0].y, 150);
	for (int index = 0; index < _linesArray.size(); index++) {
		int x3, y3, x4, y4;
        getPortalRect(index, x3, y3, x4, y4);
        //printf("PORTAL: (%d, %d, %d, %d); direction = %d; fileNumber = %d; scriptNumber = %d\n", x3, y3, x4, y4, _linesArray[index].directionIndex, _linesArray[index].fileNumber, _linesArray[index].scriptNumber);
        fillRect(x3, y3, x4, y4, 25);
	}
	/* end DEBUG rectangles */


	updateScreen();
	
	updateSceneObjectFlag();
	
	_needToLoadSavegameFlag = false;
	
	_cmdTalk = false;
	_cmdGet = false;
	_cmdLook = false;

}

void CometEngine::updateFileNumber() {
	if (_fileNumber != -1) {
        freeMarche();
        freeMarcheAndStaticObjects();
        setFileAndScriptNumber(_fileNumber, _scriptNumber);
        updateScriptNumber();
	}
}

void CometEngine::updateScriptNumber() {

	//TODO: mouse_4(0, 0x40);

	if ((_sceneObjects[0].walkStatus != 0 && _sceneObjects[0].direction == 2 && _sceneObjects[0].x < 319) ||
		(_sceneObjects[0].direction == 4 && _sceneObjects[0].x > 0)) {
		
        _sceneObjects[0].y = _sceneObjects[0].y2;
        
	} else {

        resetMarcheAndStaticObjects();
        _scriptNumber3 = _currentScriptNumber;
        _currentScriptNumber = _scriptNumber;
        _fileNumber3 = _currentFileNumber;
        _currentFileNumber = _fileNumber;
        
        sceneObjectResetDirectionAdd(&_sceneObjects[0]);
        
		_sceneObjects[0].visible = true;
		_sceneObjects[0].value5 = 0;
		_sceneObjects[0].value6 = 0;
		_sceneObjects[0].x5 = 0;
		_sceneObjects[0].y5 = 0;
		_sceneObjects[0].x6 = 319;
		_sceneObjects[0].y6 = 199;
		_palFlag = false;

		loadAndRunScript();
		
		handleSceneChange(_scriptNumber3, _fileNumber3);
		
		//TODO: mouse_4(0, 0);
		
	}
	
}

void CometEngine::updateSub02() {
	debug("CometEngine::updateSub02()");
	
	Common::Rect rect1;
	calcRect01(rect1, 0, 50);
	
	int sceneItemIndex = rectInSceneItem(rect1);

	if (sceneItemIndex != 0) {
		SceneItem *sceneItem = &_sceneItems[sceneItemIndex & 0xFF];
		if (sceneItem->paramType == 0) {
            _scriptVars3[sceneItem->itemIndex] = 1;
            _inventoryItemIndex = sceneItem->itemIndex;
            sceneItem->active = false;
            setTextEx(sceneItem->itemIndex, _textBuffer3);
		} else {
		    setTextEx(4, _textBuffer2);
		}
	}
	
}

void CometEngine::updateSub03(bool flag) {

	//printf("TODO CometEngine::updateSub03(%d)\n", flag);
	
	_itemInSight = false;
	
	debug("_mouseFlag = %d", _mouseFlag);
	
	if (_mouseFlag != 15) {
	    Common::Rect rect;
		calcRect01(rect, 0, 50);
	    int sceneItemIndex = rectInSceneItem(rect);
	    if (sceneItemIndex != 0) {
	        SceneItem *sceneItem = &_sceneItems[sceneItemIndex & 0xFF];
	        _itemInSight = true;
	        _itemDirection = _sceneObjects[0].direction;
	        _itemX = sceneItem->x;
	        _itemY = sceneItem->y - 6;
			if (flag && (!_dialogRunning || !_textFlag2)) {
				byte *textBuffer;
		        if (sceneItem->paramType == 0)
		            textBuffer = _textBuffer3;
				else
				    textBuffer = _textBuffer1;
			    setTextEx(sceneItem->itemIndex, textBuffer);
			}
		}
	}
	
	//TODO?
}

void CometEngine::sceneObjectsUpdate01() {
	for (int i = 0; i < 10; i++) {
		if (_sceneObjects[i].flag != 0)
		    sceneObjectUpdate02(&_sceneObjects[i]);
	}
	sceneObjectUpdate01(&_sceneObjects[10]);
}

void CometEngine::sceneObjectsUpdate02() {
	for (int i = 0; i < 11; i++) {
		if (_sceneObjects[i].flag != 0) {
		    bool flag = sceneObjectUpdate04(i);
		    if (_sceneObjects[i].walkStatus & 3)
		    	sceneObjectUpdate03(&_sceneObjects[i], i, flag);
		}
	}
}

void CometEngine::updateStaticObjects() {

	_spriteArray.clear();

	// FIXME
	if (!_staticObjects)
		return;

	byte *sec00 = _staticObjects->getSubSection(0, 0);
	int count = sec00[1];

	sec00 += 8;
	
	for (int i = 0; i < count; i++) {

		SpriteDraw temp;
		temp.y = sec00[0];
		temp.index = 16;
		_spriteArray.push_back(temp);
		
		sec00 += 8;

	}

}

void CometEngine::sceneObjectsUpdate03() {
	for (int i = 0; i < 11; i++) {
		if (_sceneObjects[i].flag != 0 && _sceneObjects[i].visible) {
		    sceneObjectUpdate05(_sceneObjects[i].y, i);
		}
	}
}

void CometEngine::updateSceneObjectFlag() {
	if (_sceneObjects[0].flag > 0 && _sceneObjects[0].flag < 99 && (_gameLoopCounter & 0x1FF) == 0) {
	    _sceneObjects[0].flag++;
	}
}

void CometEngine::drawSceneAnims() {
	//TODO: Real stuff

	//TODO: setScreenRectAll();
	
	byte *va2sec00 = _staticObjects->getSubSection(0, 0) + 2;
	byte *va2sec1 = _staticObjects->getSection(1);

	for (int i = 0; i < _spriteArray.size(); i++) {

		if (_spriteArray[i].index < 16) {
		    drawSceneAnimsSub(_spriteArray[i].index);
		} else {
			int frameCount = READ_LE_UINT16(va2sec00);
			int index = READ_LE_UINT16(va2sec00 + 2);
			int x = READ_LE_UINT16(va2sec00 + 4);
			int y = READ_LE_UINT16(va2sec00 + 6);
			/* TODO?: Seems to work fine as is
			if (frameCount == 1) {
			} else {
			}
			*/
			_staticObjects->runSeq1(index, x, y);
            va2sec00 += 8;
		}
		
	}

	if (_itemInSight && _sceneObjects[0].direction != 1)
    	drawLineOfSight();
	
}

void CometEngine::drawSceneAnimsSub(int objectIndex) {

	SceneObject *sceneObject = getSceneObject(objectIndex);
	
	int x = sceneObject->x, y = sceneObject->y;
	int deltaX = sceneObject->deltaX, deltaY = sceneObject->deltaY;
	
	Anim *anim = _marcheItems[sceneObject->marcheIndex].anim;

	byte *sec2 = anim->getSubSection(2, sceneObject->animIndex) + 2;
	
	//printf("setScreenRect(%d, %d, %d, %d)\n", sceneObject->x5, sceneObject->y5, sceneObject->x6, sceneObject->y6);
	//TODO: setScreenRect(sceneObject->x5, sceneObject->y5, sceneObject->x6, sceneObject->y6);

	if (sceneObject->directionChanged == 2) {
		sceneObject->value4 = drawSceneObject(anim, sec2, sceneObject->animFrameIndex, sceneObject->value4,
			x, y, sceneObject->animFrameCount);
	} else {
	    if (objectIndex == 0 && _itemInSight && sceneObject->direction == 1)
            drawLineOfSight();
		int index = READ_LE_UINT16(sec2 + sceneObject->animFrameIndex * 8);
		anim->runSeq1(index, x, y);
	}


}

int CometEngine::drawSceneObject(Anim *anim, byte *sec2, int animFrameIndex, int value4, int x, int y, int animFrameCount) {

	int index = READ_LE_UINT16( sec2 + animFrameIndex * 8 );
	int mulVal = READ_LE_UINT16( sec2 + animFrameIndex * 8 + 2 );
	int gfxMode = mulVal >> 14;
	mulVal &= 0x3FFF;
	int lx = x, ly = y;

	byte *lsec2 = sec2;
	for (int i = 0; i <= animFrameIndex; i++) {
	    lx += (int16)READ_LE_UINT16( lsec2 + 4 );
	    ly += (int16)READ_LE_UINT16( lsec2 + 6 );
	    lsec2 += 8;
	}

	//printf("x = %d; y = %d; lx = %d; ly = %d; gfxMode = %d; mulVal = %d\n", x, y, lx, ly, gfxMode, mulVal);
	
	if (gfxMode == 0) {
	    anim->runSeq1(index, lx, ly);
#if 0
	} else if (gfxMode == 1) {
		//TEST ONLY
	    //anim->runSeq1(index, lx, ly);
	    //anim->runSeq1(index, 0, 100);
#endif
 	} else {
 	
		debug("CometEngine::drawSceneObject()  gfxMode == %d not yet implemented", gfxMode);
		
		/*
		// Dump Anim
		error("Comet: unrecoverable error");
		*/

	}

	return 0;
}

void CometEngine::updateTextDialog() {
	
	if (_textFlag2 || _flag03)
	    updateText();
	    
	if (_dialogRunning)
	    updateDialog();
	
}

void CometEngine::updateText() {

	//TODO

	SceneObject *sceneObject = getSceneObject(_sceneObjectIndex);
	int x, y;

	if (sceneObject->textX != -1) {
	    x = sceneObject->textX;
	    y = sceneObject->textY;
	} else {
	    x = sceneObject->x;
	    y = sceneObject->y - _textMaxTextHeight - 50;
	}

    drawBubble( x - _textMaxTextWidth - 4, y - 4, x + _textMaxTextWidth + 4, y + _textMaxTextHeight );

    drawText3(_currentText, x + 1, y, _textColor, 0);
    
	_textDuration--;
	
	if (_talkieMode == 0 && _textDuration <= 0) {
	    _textFlag2 = _textFlag1;
	    if (_textFlag1) {
	        setText(_textNextPos);
		} else {
		    resetTextValues();
		}
	}
	
	if (_talkieMode == 1 && _textDuration <= 0) {
	    _textFlag2 = _textFlag1;
	    if (_textFlag1) {
	        setText(_textNextPos);
		} else {
		    if (!_mixer->isSoundHandleActive(_voiceHandle)) {
		    	resetTextValues();
		    } else {
		        _textDuration = 2;
		        _textFlag2 = true;
			}
		}
	}

	if (_talkieMode == 2 && _textDuration <= 0) {
	    _textFlag2 = _textFlag1;
	    if (_textFlag1) {
	        setText(_textNextPos);
		} else {
		    if (!_mixer->isSoundHandleActive(_voiceHandle)) {
		    	resetTextValues();
			}
		}
	}

}

void CometEngine::updateDialog() {

	int oldDialogSelectedItemIndex;
	
	oldDialogSelectedItemIndex = _dialogSelectedItemIndex;
	
	if (_mouseButtons4 & 1) {
	    waitForKeys();
	    if (_dialogSelectedItemIndex > 0)
	    	_dialogSelectedItemIndex--;
	} else if (_mouseButtons4 & 2) {
		waitForKeys();
		if (_dialogSelectedItemIndex < _dialogItems.size() - 1)
		    _dialogSelectedItemIndex++;
	}
	
	if (oldDialogSelectedItemIndex == _dialogSelectedItemIndex) {
	    // TODO: Handle selection by mouse
	} else {
	    // TODO: Move mouse cursor to center of selected dialog item
	}

	if (oldDialogSelectedItemIndex != _dialogSelectedItemIndex) {
	    // Reset the text color
	    _dialogTextColor = 79;
	}
	
	drawDialogTextBubbles();

	// The following was in dialogHandleInput() in the original code, we do it right here

    //handleEvents();
	
	debug("Dialog(2)::_keyScancode = %d", _keyScancode);

	// TODO: Check for mouseclick later, too
	if (_keyScancode == Common::KEYCODE_RETURN && _dialogSelectedItemIndex != -1) {
	    //DEBUG: if (_talkieMode == 1)
		{
	        textProc2(0, _dialogItems[_dialogSelectedItemIndex].index, 0);
	        //TODO: loop with updateTalkAnims()
		}
		_dialogRunning = false;
	}
	
}

void CometEngine::updateTalkAnims() {
	//TODO
}

void CometEngine::sceneObjectUpdate01(SceneObject *sceneObject) {

	if (sceneObject->animSubIndex2 == -1) {

	    uint16 temp1, temp2;

		// FIXME: This check is not in the original, find out why it's needed here...
		if (sceneObject->marcheIndex == -1)
		    return;

		byte *sec2 = _marcheItems[sceneObject->marcheIndex].anim->getSubSection(2, sceneObject->animIndex) + 2;
	    sec2 += (sceneObject->animFrameIndex * 8) + 2;

	    temp1 = READ_LE_UINT16(sec2);
	    temp2 = temp1 >> 14;
	    temp1 &= 0x3FFF;

		if (temp2 == 1) {
		    if (temp1 < 1)
				temp1 = 1;
			if (sceneObject->value4 >= temp1 - 1) {
			    sceneObject->value4 = 0;
			    sceneObject->animFrameIndex++;
			}
		} else {
			sceneObject->animFrameIndex++;
		}

		if (sceneObject->animFrameIndex >= sceneObject->animFrameCount) {
		    sceneObject->animFrameIndex = 0;
		    if (sceneObject->animIndex < 4) {
		        if (_portraitTalkCounter == 0) {
		            if (_talkieMode == 0) {
		                _portraitTalkAnimNumber = randomValue(4);
		                if (_portraitTalkAnimNumber == 0)
		                    _portraitTalkCounter = 1;
					} else {
		                _portraitTalkAnimNumber = randomValue(3);
		                if (!_narOkFlag)
                      		_portraitTalkAnimNumber = 0;
					}
				} else {
				    _portraitTalkCounter++;
				    if (((_talkieMode == 1 || _talkieMode == 2) && _portraitTalkCounter == 1) || _portraitTalkCounter == 10)
				        _portraitTalkCounter = 0;
				}
				sceneObjectSetAnimNumber(sceneObject, _portraitTalkAnimNumber);
			}
		}

	} else {
	    sceneObject->value4 = 0;
	}
	
}

void CometEngine::sceneObjectUpdate02(SceneObject *sceneObject) {
	
	if (sceneObject->directionChanged == 1) {
	    sceneObject->directionChanged = 0;
	    sceneObjectSetAnimNumber(sceneObject, sceneObject->direction + sceneObject->directionAdd - 1);
	} else {

	    if (sceneObject->animSubIndex2 == -1) {
	        uint16 temp1, temp2;
	        
			byte *sec2 = _marcheItems[sceneObject->marcheIndex].anim->getSubSection(2, sceneObject->animIndex) + 2;
	        sec2 += (sceneObject->animFrameIndex * 8) + 2;

            temp1 = READ_LE_UINT16(sec2);
            temp2 = temp1 >> 14;
            temp1 &= 0x3FFF;
            
			if (temp2 == 1) {
			    if (temp1 < 1)
					temp1 = 1;
				if (sceneObject->value4 >= temp1 - 1) {
				    sceneObject->value4 = 0;
				    sceneObject->animFrameIndex++;
				}
			} else {
				sceneObject->animFrameIndex++;
			}
			
			if (sceneObject->animFrameIndex >= sceneObject->animFrameCount)
			    sceneObject->animFrameIndex = 0;

		} else {
			sceneObject->value4 = 0;
		}
		
	}
	
}

void CometEngine::resetVars() {

	//TODO: scDisableRectFlag();
	//TODO: _palValue = 255;
	//TODO: g_sp_byte_1 = 0;
	_cmdGet = false;
	_cmdLook = false;
	_cmdTalk = false;
 	_linesArray.clear();
	_mouseFlag = 0;
	_sceneItems.clear();

}

void CometEngine::sceneObjectDirection1(int objectIndex, SceneObject *sceneObject) {

	debug("sceneObjectDirection1 %d", objectIndex);

	int x = sceneObject->x;
	int y = sceneObject->y;
	
	switch (sceneObject->direction) {
	case 1:
	case 3:
	    if (randomValue(2) == 0) {
	        x = _blockingTestRect.left - (sceneObject->deltaX + 2);
		} else {
		    x = _blockingTestRect.right + (sceneObject->deltaX + 2);
		}
	    break;
	case 2:
	case 4:
	    if (randomValue(2) == 0) {
	        y = _blockingTestRect.top - 2;
		} else {
		    y = _blockingTestRect.bottom + (sceneObject->deltaY + 2);
		}
	    break;
	}

	sceneObjectUpdateDirection2(objectIndex, x, y);

}

void CometEngine::sceneObjectUpdateDirectionTo(int objectIndex, SceneObject *sceneObject) {

    debug("CometEngine::sceneObjectUpdateDirectionTo()  objectIndex = %d", objectIndex);
    debug("CometEngine::sceneObjectUpdateDirectionTo()  sceneObject->value5 = %d", sceneObject->value5);

    if (sceneObject->value5 == 1 || sceneObject->value5 == 2) {
		// TODO
		debug("CometEngine::sceneObjectUpdateDirectionTo()");
		sceneObjectDirection2(objectIndex, sceneObject);
	} else if (sceneObject->value5 == 6 && sceneObject->value6 == 6 && sceneObject->linesIndex == 0) {
		// TODO
		debug("CometEngine::sceneObjectUpdateDirectionTo()");
 _system->delayMillis(5000);
		sceneObject->value6 = 0;
		sceneObjectResetDirectionAdd(sceneObject);
		if (sceneObject->flag2 == 1) {
		    sceneObjectUpdateFlag(sceneObject, sceneObject->flag);
		}
	} else {
		sceneObjectDirection1(objectIndex, sceneObject);
	}

}

void CometEngine::sceneObjectUpdate03(SceneObject *sceneObject, int objectIndex, bool flag) {

	debug("CometEngine::sceneObjectUpdate03()");

	if (!flag)
        sceneObjectUpdateDirectionTo(objectIndex, sceneObject);
	
	int comp = comparePointXY(sceneObject->x, sceneObject->y, sceneObject->x2, sceneObject->y2);
	
	debug("## %d, %d -> %d, %d; %d; %02X", sceneObject->x, sceneObject->y, sceneObject->x2, sceneObject->y2, comp, sceneObject->walkStatus);
	fillRect(sceneObject->x2 - 6, sceneObject->y2 - 6, sceneObject->x2 + 6, sceneObject->y2 + 6, 220);
	drawDottedLine(sceneObject->x, sceneObject->y, sceneObject->x2, sceneObject->y2, 100);
	
	if (comp == 3 || ((sceneObject->walkStatus & 8) && (comp == 1)) || ((sceneObject->walkStatus & 0x10) && (comp == 2))) {
	    debug("--1");
	
	    if (sceneObject->walkStatus & 4) {
	        sceneObjectUpdateDirection2(objectIndex, sceneObject->x3, sceneObject->y3);
	        sceneObject->walkStatus &= 0xFFFB;
		} else {
		    sceneObjectResetDirectionAdd(sceneObject);
		}
		
	} else if ((sceneObject->walkStatus & 3) == comp) {
		debug("--2");
        sceneObject->walkStatus ^= 3;
        sceneObjectCalcDirection(sceneObject);
	}

}

bool CometEngine::sceneObjectUpdate04(int objectIndex) {

	debug("CometEngine::sceneObjectUpdate04(%d)", objectIndex);

	SceneObject *sceneObject = getSceneObject(objectIndex);

	if (sceneObject->directionAdd != 4)
	    return false;

	int x = sceneObject->x;
    int y = sceneObject->y;

	debug("CometEngine::sceneObjectUpdate04(%d)  old: %d, %d", objectIndex, x, y);

	Anim *anim = _marcheItems[sceneObject->marcheIndex].anim;

 	byte *sec2 = anim->getSubSection(2,	sceneObject->animIndex) + 2;
 	int16 xAdd = (int16)READ_LE_UINT16(sec2 + sceneObject->animFrameIndex * 8 + 4);
 	int16 yAdd = (int16)READ_LE_UINT16(sec2 + sceneObject->animFrameIndex * 8 + 6);

 	//TODO: SceneObject_sub_8243(sceneObject->direction, &xAdd, &yAdd);

 	x += xAdd;
 	y += yAdd;
 	
 	if (sceneObject->walkStatus & 3) {
        sceneObjectGetXY1(sceneObject, x, y);
		debug("CometEngine::sceneObjectUpdate04(%d)  target: %d, %d", objectIndex, x, y);
	}

	if (sceneObject->value5 != 8) {

	    uint16 collisionType = checkCollision(objectIndex, x, y, sceneObject->deltaX, sceneObject->deltaY, sceneObject->direction);
	    
	    //printf("collisionType = %04X\n", collisionType);
	    
	    if (collisionType != 0) {
	        collisionType = handleCollision(sceneObject, objectIndex, collisionType);
	        if (collisionType == 0)
	            return false;
		} else {
	    	sceneObject->value5 = 0;
	    }

	}

	debug("CometEngine::sceneObjectUpdate04(%d)  new: %d, %d", objectIndex, x, y);

	sceneObject->x = x;
	sceneObject->y = y;

	return true;

}

void CometEngine::sceneObjectUpdate05(int y, int objectIndex) {

	uint32 index = 0;
	for (index = 0; index < _spriteArray.size(); index++) {
	    if (_spriteArray[index].y > y)
	        break;
	}

	SpriteDraw temp;
	temp.y = y;
	temp.index = objectIndex;
	_spriteArray.insert_at(index, temp);

}

void CometEngine::setPartialPalette(byte *palette, int start, int count) {
    byte colors[1024];
    for (int i = start; i < count; i++) {
		colors[i * 4 + 0] = palette[i * 3 + 0];
		colors[i * 4 + 1] = palette[i * 3 + 1];
		colors[i * 4 + 2] = palette[i * 3 + 2];
		colors[i * 4 + 3] = 0;
    }
    _system->getPaletteManager()->setPalette(colors, start, count);
}

void CometEngine::setFullPalette(byte *palette) {
    setPartialPalette(palette, 0, 256);
}

void CometEngine::loadAndRunScript() {

	Common::File fd;
	int ofs;

	fd.open(RName);
	fd.seek(_currentScriptNumber * 4);
	fd.read(&ofs, 4);
	fd.seek(ofs);
	fd.read(_scriptData, 3000);
	fd.close();

	if (!_loadingGameFlag) {
	    resetVars();
	    sceneObjectsResetFlags();
	    initializeScript();
	} else {
	    //TODO: ScriptInterpreter_initializeAfterLoadGame
	}

}

void CometEngine::freeMarcheAndStaticObjects() {
	freeMarche();
	if (_staticObjects) {
		delete _staticObjects;
		_staticObjects = NULL;
	}
}

void CometEngine::resetMarcheAndStaticObjects() {
	resetTextValues();
	freeMarcheAndStaticObjects();
}

void CometEngine::updateScreen() {

	//TODO: seg011:0003 - seg011:004C
	
	if (_currentFileNumber == 9 && _currentScriptNumber == 0 && _paletteValue2 == 0) {
	    memcpy(_paletteBuffer, _ctuPal, 768);
	    memcpy(_ctuPal, _pali0Pal, 768);
	    memcpy(_palette, _pali0Pal, 768);
		memset(_workScreen, 0, 64000);
		setFullPalette(_ctuPal);
		_paletteValue2 = 3;
	} else if (_currentFileNumber == 9 && _currentScriptNumber == 1 && _paletteValue2 == 3) {
	    memcpy(_ctuPal, _cdintroPal, 768);
	    memcpy(_palette, _cdintroPal, 768);
		memset(_workScreen, 0, 64000);
		setFullPalette(_ctuPal);
		_paletteValue2 = 2;
	} else if (_currentFileNumber == 5 && _currentScriptNumber == 0 && (_paletteValue2 == 2 || _paletteValue2 == 3)) {
	    memcpy(_ctuPal, _paletteBuffer, 768);
	    memcpy(_palette, _paletteBuffer, 768);
		memset(_workScreen, 0, 64000);
		setFullPalette(_ctuPal);
		_paletteValue2 = 0;
	} else if (_currentFileNumber == 0 && _currentScriptNumber == 0 && _paletteValue2 != 0) {
	    memcpy(_ctuPal, _paletteBuffer, 768);
	    memcpy(_palette, _paletteBuffer, 768);
		setFullPalette(_ctuPal);
		_paletteValue2 = 0;
	}

    if (_screenTransitionEffectFlag && _screenZoomFactor == 0 && _paletteMode == 0) {
        screenTransitionEffect();
	} else if (_paletteMode == 1) {
	    paletteFadeIn();
	} else if (_paletteMode == 2) {
	    paletteFadeOut();
	} else {

	    switch (_screenZoomFactor) {
	    case 0:
	        _system->copyRectToScreen(_workScreen, 320, 0, 0, 320, 200);
	        _system->updateScreen();
	        break;
		case 1:
      		screenZoomEffect2x(_screenZoomXPos, _screenZoomYPos);
      		break;
		case 2:
      		screenZoomEffect3x(_screenZoomXPos, _screenZoomYPos);
      		break;
		case 3:
      		screenZoomEffect4x(_screenZoomXPos, _screenZoomYPos);
      		break;
		default:
		    break;
		}

    	//_system->delayMillis(40);
    	_system->delayMillis(5);//DEBUG
	}

}

void CometEngine::buildPalette(byte *sourcePal, byte *destPal, int value) {
	for (int i = 0; i < 768; i++)
	    destPal[i] = (sourcePal[i] * value) >> 8;
}

void CometEngine::paletteFadeIn() {

	buildPalette(_ctuPal, _palette, 0);
	setFullPalette(_palette);
	_system->updateScreen();
	_system->copyRectToScreen(_workScreen, 320, 0, 0, 320, 200);

	int value = 0;
	while (value < 255) {
		buildPalette(_ctuPal, _palette, value);
		setFullPalette(_palette);
		_system->updateScreen();
		value += _paletteValue;
		_system->delayMillis(10);
	}

	buildPalette(_ctuPal, _palette, 255);
	setFullPalette(_palette);
	_system->updateScreen();
	
	_paletteMode = 0;
	_palFlag = 0;

}

void CometEngine::paletteFadeOut() {

	buildPalette(_ctuPal, _palette, 255);
	setFullPalette(_palette);
	_system->updateScreen();

	int value = 255;
	while (value > 0) {
		buildPalette(_ctuPal, _palette, value);
		setFullPalette(_palette);
		_system->updateScreen();
		value -= _paletteValue;
		_system->delayMillis(10);
	}

	buildPalette(_ctuPal, _palette, 0);
	setFullPalette(_palette);
	_system->updateScreen();

	_paletteMode = 0;
	_palFlag = 1;

}

void CometEngine::resetHeroDirectionChanged() {
    _mouseFlag = false;
    if (_sceneObjects[0].directionChanged == 2)
        _sceneObjects[0].directionChanged = 0;
}

void CometEngine::textProc(int objectIndex, int narSubIndex, int color) {

    _sceneObjectIndex = objectIndex;
    _narSubIndex = narSubIndex;
    
    WRITE_LE_UINT32(_textBuffer1, 4);
    
    loadString(_narFileIndex + 3, _narSubIndex, _textBuffer1 + 4);
    
    if (_talkieMode == 0 || _talkieMode == 1) {
        setText(getTextEntry(0, _textBuffer1));
    }

	if (_talkieMode == 2 || _talkieMode == 1) {
	    playVoice(_narSubIndex);
	}

    _textFlag2 = true;
    _textColor = color;

}

void CometEngine::textProc2(int objectIndex, int narSubIndex, int animNumber) {

	SceneObject *sceneObject = getSceneObject(objectIndex);
	
	textProc(objectIndex, narSubIndex, sceneObject->color);

	if (animNumber != 0xFF) {
	    _animIndex = sceneObject->animIndex;
	    _animSubIndex2 = sceneObject->animSubIndex2;
	    _animSubIndex = sceneObject->animFrameIndex;
	    sceneObjectSetAnimNumber(sceneObject, animNumber);
	    sceneObject->directionChanged = 2;
	} else {
	    _animIndex = -1;
	}

	_curScript->status |= kScriptTalking;
	_scriptBreakFlag = true;

}

int CometEngine::randomValue(int maxValue) {
    if (maxValue >= 2)
        return g_system->getMillis() % maxValue;
    else
        return 0;
}

void CometEngine::drawBubble(int x1, int y1, int x2, int y2) {

	int height = (y2 - y1 + 8) / 8 * 8 - (y2 - y1);
	
	x2 += (x2 - x1 + 8) / 8 * 8 - (x2 - x1);
	y2 += height;
	
	if (x1 < 0) {
	    x2 -= x1;
	    x1 = 0;
	}
	
	if (x2 > 319) {
	    x1 -= x2 - 319;
	    x2 = 319;
	}
	
	if (y1 < 0) {
	    height = y2 - y1;
	    y1 = 0;
	    y2 = height + y1;
	}
	
	if (y2 > 199) {
	    height = y2 - y1;
	    y2 = 199;
	    y1 = y2 - height;
	}
	
	int xPos, yPos;

	for (yPos = y1 + 8; y2 - 8 >= yPos; yPos += 8) {
		for (xPos = x1 + 8; x2 - 8 > xPos; xPos += 8) {
		    _bulleVa2->runSeq1(8, xPos, yPos);
		}
	}

	for (xPos = x1 + 8; x2 - 8 > xPos; xPos += 8) {
	    _bulleVa2->runSeq1(3, xPos, y1 + 8);
	    _bulleVa2->runSeq1(4, xPos, y2);
	}

	for (yPos = y1 + 16; yPos < y2; yPos += 8) {
	    _bulleVa2->runSeq1(1, x1, yPos);
	    _bulleVa2->runSeq1(6, x2 - 16, yPos);
	}
	
	_bulleVa2->runSeq1(0, x1, y1 + 8);
	_bulleVa2->runSeq1(5, x2 - 16, y1 + 8);
	_bulleVa2->runSeq1(2, x1, y2);
	_bulleVa2->runSeq1(7, x2 - 16, y2);

}

void CometEngine::decodeText(byte *text, int size, int key) {
    uint8 tempByte = 0x54;
    for (int curOfs = 0; curOfs < size; curOfs++)
        text[curOfs] = text[curOfs] - tempByte * (key + curOfs + 1);
}

uint32 CometEngine::loadString(int index, int subIndex, byte *text) {
    Common::File fd;
    uint32 blockOffset, subBlockStartOffset, subBlockSize;
    uint32 subBlockOffset, subBlockNextOffset;
    //TODO: Use the language-specific CC4-file
    fd.open("E.CC4");
    fd.seek(index * 4);
    fd.read(&blockOffset, 4);
    fd.seek(blockOffset);
    fd.read(&subBlockStartOffset, 4);
    fd.seek(blockOffset + subIndex * 4);
    fd.read(&subBlockOffset, 4);
    fd.read(&subBlockNextOffset, 4);
    fd.seek(blockOffset + subBlockOffset);
    subBlockSize = subBlockNextOffset - subBlockOffset + 1;
    fd.read(text, subBlockSize);
    fd.close();
    decodeText((byte*)text, subBlockSize, subBlockOffset - subBlockStartOffset);
    return subBlockSize;
}

void CometEngine::loadTextData(byte *textBuffer, int index, int size) {
	Common::File fd;
	int ofs, chunkSize;
    //TODO: Use the language-specific CC4-file
	fd.open("E.CC4");
	fd.seek(index * 4);
	fd.read(&ofs, 4);
	fd.seek(ofs);
	fd.read(textBuffer, size);
	fd.close();
	chunkSize = READ_LE_UINT32(textBuffer);
	decodeText(textBuffer + chunkSize, size - chunkSize, 0);
}

char *CometEngine::getTextEntry(int index, byte *textBuffer) {
	return (char*)(textBuffer + READ_LE_UINT32(textBuffer + index * 4) + 1);
}

void CometEngine::setText(char *text) {
	
	int counter = 0;

    _currentText = text;

	_textMaxTextHeight = 0;
	_textMaxTextWidth = 0;
	_textFlag1 = false;
	_textDuration = 0;
	
	while (*text != '*') {
		int textWidth = _font->getTextWidth(text);
        _textDuration += textWidth / 4;
        if (_textDuration < 100)
            _textDuration = 100;
		if (textWidth > _textMaxTextWidth)
		    _textMaxTextWidth = textWidth;
		text += strlen(text) + 1;
		if (textWidth != 0)
        	_textMaxTextHeight++;
		counter++;
		if (counter == 3 && *text != '*') {
		    _textFlag1 = true;
		    break;
		}
	}

    _textNextPos = text;
    _textMaxTextWidth /= 2;
    _textMaxTextHeight *= 8;
    
    if (_textSpeed == 0) {
        _textDuration /= 2;
	} else if (_textSpeed == 2) {
        _textDuration = _textDuration / 2 + _textDuration;
	}
	
}

void CometEngine::resetTextValues() {
	_dialogRunning = false;
	_flag03 = false;
	_textFlag2 = false;
}

int CometEngine::drawText3(char *text, int x, int y, int color, int flag) {

	int tw = 0, linesDrawn = 0, textX = x, textY = y;
	
	if (textY < 3)
	    textY = 3;
	    
    _font->setColor(color);
	    
	while (*text != '*' && ++linesDrawn <= 3) {

	    int textWidth, textWidth2;
	
	    if (flag == 0) {
	        textWidth = _font->getTextWidth(text);
            textWidth2 = textWidth / 2;
            textX = x - textWidth2;
            tw = x + textWidth2;
			if (textX < 3)
			    textX = 3;
			if (tw > 316)
			    textX -= tw - 316;
		} else {
			textWidth2 = 1;//HACK
		}

		if (textWidth2 != 0) {
		    _font->drawText(textX, textY, _workScreen, text);
		    textY += 8;
		}
		
		text += strlen(text) + 1;

	}
	
	return textY;

}

void CometEngine::drawDialogTextBubbles() {

	int x, y;
	byte color1, color2;

	//TODO: Before...
	
	_dialogRects.clear();
	
	x = _dialogTextX;
	y = _dialogTextY;
	
	if (_sceneObjects[0].color == 25)
	    color1 = 22;
 	else
 	    color1 = _sceneObjects[0].color;
 	    
	for (int i = 0; i < _dialogItems.size(); i++) {
	
		color2 = color1;
		
		if (i == _dialogSelectedItemIndex) {
		    if (_sceneObjects[0].color == 25) {
		        color2 = _dialogTextColor;
		        _dialogTextColor += _dialogTextColorInc;
		        if (_dialogTextColor > 25) {
		            _dialogTextColor = 25;
		            _dialogTextColorInc = -1;
				} else if (_dialogTextColor < 22) {
		            _dialogTextColor = 22;
		            _dialogTextColorInc = 1;
				}
			} else if (_textColorFlag & 1) {
			    color2 = _sceneObjects[0].color;
			} else {
			    color2 = 159;
			}
		}
		
		setText(_dialogItems[i].text);

		drawBubble(x - 4, y - 4, x + _textMaxTextWidth * 2 + 4, y + _textMaxTextHeight);

		y = drawText3(_dialogItems[i].text, x, y, color2, 1);
		
		RectItem rect;
		rect.x = x - 4;
		rect.y = y - 4 - _textMaxTextHeight;
		rect.x2 = x + _textMaxTextWidth * 2 + 4;
		rect.y2 = y;
		rect.id = i;
		_dialogRects.push_back(rect);

		y += 8;
		
	}
	
	//TODO: After...

}

void CometEngine::initPointsArray2() {

    int x1, y1, x2, y2, temp, tempY = 0;
    byte *xb = _xBuffer;

    for (int i = 0; i < _pointsArray.size() - 1; i++) {
        x1 = _pointsArray[i].x;
        y1 = _pointsArray[i].y;
        x2 = _pointsArray[i + 1].x;
        y2 = _pointsArray[i + 1].y;
        x2 -= x1;
        if (x2 != 0) {
            y2 -= y1;
            tempY = y1;
            y1 = 1;
            if (y2 < 0) {
                y2 = -y2;
                y1 = -y1;
            }
            if (x2 > y2) {
                temp = x2 >> 1;
                for (int j = 0; j < x2; j++) {
                    *xb++ = tempY;
                    temp += y2;
                    if (temp >= x2) {
                        temp -= x2;
                        tempY += y1;
                    }
                }
            } else {
                temp = y2 >> 1;
                for (int j = 0; j < y2; j++) {
                    tempY += y1;
                    temp += x2;
                    if (temp >= y2) {
                        temp -= y2;
                        *xb++ = tempY;
                    }
                }
            }
        }
    }

    *xb++ = tempY;

}

int CometEngine::Points_getY_sub_8419(int x, int y) {
    int yp = 0;
    for (int i = 0; i < _pointsArray.size(); i++) {
        yp = _pointsArray[i].y;
        if (_pointsArray[i].x > x && yp >= y)
            break;
    }
    if (yp >= 199)
        return 190;
    else
        return yp;
}

int CometEngine::Points_getY_sub_8477(int x, int y) {
    int yp = 0;
    for (int i = _pointsArray.size() - 1; i >= 0; i--) {
        yp = _pointsArray[i].y;
        if (_pointsArray[i].x < x && yp >= y)
            break;
    }
    if (yp >= 199)
        return 190;
    else
        return yp;
}

int CometEngine::checkCollisionWithScenePortals(const Common::Rect &rect, int direction) {

	int x, y, x2, x3, y3, x4, y4;
	
	x = rect.left;
	y = rect.top;
	x2 = rect.right;

	for (int index = 0; index < _linesArray.size(); index++) {
	    bool flag = false;
		if (_linesArray[index].directionIndex == direction) {
            getPortalRect(index, x3, y3, x4, y4);
            if (direction == 1 || direction == 3) {
                flag = (x >= x3) && (x2 <= x4);
			} else if (direction == 2) {
			    flag = (y >= y3) && (y <= y4) && (x2 >= x3);
			} else if (direction == 4) {
			    flag = (y >= y3) && (y <= y4) && (x <= x4);
			}
			if (flag)
			    return index | 0x400;
		}
	}
	
	return 0;
}

void CometEngine::rect_sub_CC94(int &x, int &y, int deltaX, int deltaY) {

	if (x - deltaX < 0)
	    x = deltaX + 1;
	if (x + deltaX > 319)
	    x = 319 - deltaX - 1;

	Common::Rect tempRect(x - deltaX, y - deltaY, x + deltaX, y);
    
    // FIXME: Make me beaufiful
	if (checkCollisionWithScenePortals(tempRect, 1) ||
		checkCollisionWithScenePortals(tempRect, 2) ||
		checkCollisionWithScenePortals(tempRect, 3) ||
		checkCollisionWithScenePortals(tempRect, 4))
	    return;
	    
	if (y - deltaY <= _xBuffer[x - deltaX])
	    y = _xBuffer[x - deltaX] + deltaY + 2;
	    
	if (y - deltaY <= _xBuffer[x + deltaX])
	    y = _xBuffer[x + deltaX] + deltaY + 2;

	if (y > 199)
	    y = 199;

}

void CometEngine::screenZoomEffect2x(int x, int y) {

    if (x - 80 < 0) x = 0;
    if (x > 159) x = 159;
    if (y - 80 < 0) y = 0;
    if (y > 99) y = 99;

    byte *vgaScreen = (byte*)malloc(64000);
    byte *sourceBuf = _workScreen + x + (y * 320);
    byte *destBuf = vgaScreen;

    for (int yc = 0; yc < 100; yc++) {

        for (int xc = 0; xc < 160; xc++) {
            byte pixel = *sourceBuf++;
            *destBuf++ = pixel;
            *destBuf++ = pixel;
        }

        sourceBuf -= 160;

        for (int xc = 0; xc < 160; xc++) {
            byte pixel = *sourceBuf++;
            *destBuf++ = pixel;
            *destBuf++ = pixel;
        }

        sourceBuf += 160;

    }

	_system->copyRectToScreen(vgaScreen, 320, 0, 0, 320, 200);
	_system->updateScreen();

    delete[] vgaScreen;

}

void CometEngine::screenZoomEffect3x(int x, int y) {

    if (x - 53 < 0) x = 0;
    if (x > 213) x = 213;
    if (y - 50 < 0) y = 0;
    if (y > 133) y = 133;

    byte *vgaScreen = (byte*)malloc(64000);
    byte *sourceBuf = _workScreen + x + (y * 320);
    byte *destBuf = vgaScreen;

    for (int yc = 0; yc < 66; yc++) {

        byte pixel;

        for (int xc = 0; xc < 106; xc++) {
            pixel = *sourceBuf++;
            *destBuf++ = pixel;
            *destBuf++ = pixel;
            *destBuf++ = pixel;
        }
        *destBuf++ = pixel;
        *destBuf++ = pixel;

        sourceBuf -= 106;

        for (int xc = 0; xc < 106; xc++) {
            pixel = *sourceBuf++;
            *destBuf++ = pixel;
            *destBuf++ = pixel;
            *destBuf++ = pixel;
        }
        *destBuf++ = pixel;
        *destBuf++ = pixel;

        sourceBuf -= 106;

        for (int xc = 0; xc < 106; xc++) {
            pixel = *sourceBuf++;
            *destBuf++ = pixel;
            *destBuf++ = pixel;
            *destBuf++ = pixel;
        }
        *destBuf++ = pixel;
        *destBuf++ = pixel;

        sourceBuf += 214;

    }

    memset(destBuf, 0, 640);

	_system->copyRectToScreen(vgaScreen, 320, 0, 0, 320, 200);
	_system->updateScreen();

    delete[] vgaScreen;

}

void CometEngine::screenZoomEffect4x(int x, int y) {

    if (x - 40 < 0) x = 0;
    if (x > 239) x = 239;
    if (y - 44 < 0) y = 0;
    if (y > 149) y = 149;

    byte *vgaScreen = (byte*)malloc(64000);
    byte *sourceBuf = _workScreen + x + (y * 320);
    byte *destBuf = vgaScreen;

    for (int yc = 0; yc < 50; yc++) {

        byte pixel;

        for (int xc = 0; xc < 80; xc++) {
            pixel = *sourceBuf++;

            *destBuf++ = pixel;
            *destBuf++ = pixel;
            *destBuf++ = pixel;
            *destBuf++ = pixel;
            destBuf += 316;

            *destBuf++ = pixel;
            *destBuf++ = pixel;
            *destBuf++ = pixel;
            *destBuf++ = pixel;
            destBuf += 316;

            *destBuf++ = pixel;
            *destBuf++ = pixel;
            *destBuf++ = pixel;
            *destBuf++ = pixel;
            destBuf += 316;

            *destBuf++ = pixel;
            *destBuf++ = pixel;
            *destBuf++ = pixel;
            *destBuf++ = pixel;
            destBuf -= 960;

        }

        sourceBuf += 240;
        destBuf += 960;

    }

	_system->copyRectToScreen(vgaScreen, 320, 0, 0, 320, 200);
	_system->updateScreen();

    delete[] vgaScreen;

}

void CometEngine::screenTransitionEffect() {

	byte *vgaScreen = (byte*)malloc(64000);
	
	Graphics::Surface *screen = _system->lockScreen();
	memcpy(vgaScreen, screen->getPixels(), 320 * 200);
	_system->unlockScreen();

    for (int i = 0; i < 7; i++) {
        byte *sourceBuf = _workScreen + i;
        byte *destBuf = vgaScreen + i;
        for (int x = 0; x < 320 * 200 / 6; x++) {
            *destBuf = *sourceBuf;
            sourceBuf += 6;
            destBuf += 6;
        }
		_system->copyRectToScreen(vgaScreen, 320, 0, 0, 320, 200);
		_system->updateScreen();
    	_system->delayMillis(40);
    }

    free(vgaScreen);

	_screenTransitionEffectFlag = false;

}

bool CometEngine::rectCompare(const Common::Rect &rect1, const Common::Rect &rect2) {

	return ( rect1.left <= rect2.right && rect1.top <= rect2.bottom && rect1.right >= rect2.left && rect1.bottom >= rect2.top );

}

bool CometEngine::rectCompare02(int objectIndex1, int objectIndex2, int x, int y) {

	SceneObject *sceneObject1, *sceneObject2;

	sceneObject1 = getSceneObject(objectIndex1);
	sceneObject2 = getSceneObject(objectIndex2);

    Common::Rect rect1(
		sceneObject1->x - sceneObject1->deltaX,
		sceneObject1->y - sceneObject1->deltaY,
		sceneObject1->x + sceneObject1->deltaX,
		sceneObject1->y);

    Common::Rect rect2(
		sceneObject2->x - x / 2,
		sceneObject2->y - y / 2,
		sceneObject2->x + x / 2,
		sceneObject2->y + y / 2);
	
    return rectCompare(rect1, rect2);

}

bool CometEngine::isPlayerInRect(int x, int y, int x2, int y2) {

    Common::Rect rect1(x, y, x2, y2);
    Common::Rect rect2(
		_sceneObjects[0].x - _sceneObjects[0].deltaX,
		_sceneObjects[0].y - _sceneObjects[0].deltaY,
		_sceneObjects[0].x + _sceneObjects[0].deltaX,
		_sceneObjects[0].y);
    
    return rectCompare(rect1, rect2);

}

void CometEngine::handleEvents() {

    Common::Event event;
    
    _keyScancode = Common::KEYCODE_INVALID;

	// FIXME: There must be a better way
	bool waitForKeyRelease = false;

	do {

		while (g_system->getEventManager()->pollEvent(event)) {

		switch (event.type) {

			case Common::EVENT_KEYDOWN:

			    waitForKeyRelease = false;

				switch (event.kbd.keycode) {
				case Common::KEYCODE_UP:
				    _keyDirection = 1;
				    break;
				case Common::KEYCODE_DOWN:
				    _keyDirection = 2;
				    break;
				case Common::KEYCODE_LEFT:
				    _keyDirection = 4;
				    break;
				case Common::KEYCODE_RIGHT:
				    _keyDirection = 8;
				    break;
				default:
				    waitForKeyRelease = true;
				    break;
				}
	            _keyScancode = event.kbd.keycode;
				break;

			case Common::EVENT_KEYUP:

			    waitForKeyRelease = false;

				switch (event.kbd.keycode) {
				case Common::KEYCODE_UP:
				    _keyDirection &= ~1;
				    break;
				case Common::KEYCODE_DOWN:
				    _keyDirection &= ~2;
				    break;
				case Common::KEYCODE_LEFT:
				    _keyDirection &= ~4;
				    break;
				case Common::KEYCODE_RIGHT:
				    _keyDirection &= ~8;
				    break;
				default:
				    break;
				}
	            _keyScancode = event.kbd.keycode;
				break;

			case Common::EVENT_MOUSEMOVE:
				_mouseX = event.mouse.x;
				_mouseY = event.mouse.y;
				break;

			case Common::EVENT_LBUTTONDOWN:
				break;

			case Common::EVENT_LBUTTONUP:
				break;

			case Common::EVENT_RBUTTONDOWN:
				break;

			case Common::EVENT_RBUTTONUP:
				break;

			case Common::EVENT_QUIT:
				return;

			default:
				break;

			}

		}

	} while (waitForKeyRelease);
	
}

void CometEngine::waitForKeys() {
	while (_keyScancode != Common::KEYCODE_INVALID && _keyDirection != 0) {
	    handleEvents();
	}
}

void CometEngine::handleInput() {

	static const byte mouseCursorArray[] = {
		0, 1, 3, 0, 4, 4, 4, 0, 2, 2, 2, 0, 0, 0, 0, 0
	};
	
	static const byte mouseDirectionTable[] = {
		0, 0, 0, 0, 0, 0, 1, 2, 2, 4, 0, 1, 2, 3, 3, 0, 4, 2, 3, 4, 0, 1, 3, 3, 4, 0
	};

	SceneObject *sceneObject = getSceneObject(0);
	
	_mouseButtons4 = _keyDirection;
	_mouseCursor2 = mouseCursorArray[_mouseButtons4 & 0x0F];
	
	// TODO: seg009:212C...skip_mouse
	
	if ((_mouseFlag & _mouseButtons4) || _dialogRunning) {
	    _mouseCursor2 = 0;
	    _mouseButtons5 = 0;
	} else {
	    _mouseButtons5 = _mouseButtons4 & 0x80;
	}
	
	//FIXME
    _scriptMouseFlag = (_keyScancode == Common::KEYCODE_RETURN) || (_mouseButtons5 & 0x80) || (_keyDirection2 != 0);

    if (sceneObject->walkStatus & 3)
        return;
        
	if (_dialogRunning && sceneObject->directionAdd != 0) {
	    sceneObjectResetDirectionAdd(sceneObject);
	    return;
	}

    int directionAdd = sceneObject->directionAdd;

	sceneObject->x2 = sceneObject->x;
	sceneObject->y2 = sceneObject->y;
	
	if (directionAdd == 4)
	    directionAdd = 0;
	    
	if (sceneObject->direction == _mouseCursor2 && !(_mouseFlag & _mouseButtons4))
	    directionAdd = 4;
	    
	int direction = mouseDirectionTable[sceneObject->direction * 5 + _mouseCursor2];
	
	sceneObjectSetDirection(sceneObject, direction);
	sceneObjectSetDirectionAdd(sceneObject, directionAdd);
	
}

void CometEngine::skipText() {

	_textDuration = 1;
	_textFlag2 = false;
	
	while (_keyScancode != Common::KEYCODE_INVALID && _keyDirection2 != 0)
    	handleEvents();

}

void CometEngine::handleKeyInput() {

	//TODO

}

void CometEngine::getPortalRect(int index, int &x, int &y, int &x2, int &y2) {

	LineItem *lineItem = &_linesArray[index];
	
	x = lineItem->x;
	x2 = lineItem->x2;
	
	y = _xBuffer[x];
	
	if (x == x2) {
	    y2 = 199;
	} else if (lineItem->directionIndex == 3) {
	    y = 199;
		y2 = 199;
	} else {
	    y2 = _xBuffer[x2];
	}
	
	if (y > y2)
	    SWAP(y, y2);

}

void CometEngine::openVoiceFile(int index) {

	if (_narFile) {
	    _narFile->close();
	    delete _narFile;
	}
	
	if (_narOffsets)
	    delete[] _narOffsets;
	    
	char narFilename[16];
	snprintf(narFilename, 16, "D%02d.NAR", index);
	
	_narFile = new Common::File();
	_narFile->open(narFilename);
	
	if (!_narFile->isOpen()) {
	    debug("CometEngine::openVoiceFile()  Could not open %s", narFilename);
	    return;
	}
	
	_narCount = _narFile->readUint32LE() / 4;
	
	_narOffsets = new uint32[_narCount + 1];
 	_narFile->seek(0);

	for (int i = 0; i < _narCount; i++)
		_narOffsets[i] = _narFile->readUint32LE();
		
    _narOffsets[_narCount] = _narFile->size();

}
	
void CometEngine::playVoice(int number) {

	if (_mixer->isSoundHandleActive(_voiceHandle))
		_mixer->stopHandle(_voiceHandle);

	if (!_narOffsets || number >= _narCount)
	    return;

	debug("CometEngine::playVoice(): number = %d; count = %d", number, _narCount);
	    
	if (number + 1 >= _narCount) {
	    debug("CometEngine::playVoice(%d)  Voice number error from debugging rooms", number);
	    return;
	}

	if (_narOffsets[number] == 0)
	    return;

	debug("CometEngine::playVoice(): offset = %08X", _narOffsets[number]);

	_narFile->seek(_narOffsets[number]);

	int size, rate;
	
	if (_narOffsets[number + 1] <= _narOffsets[number]) {
	    debug("CometEngine::playVoice(%d)  Offset error", number);
	    return;
	}
	
	size = _narOffsets[number + 1] - _narOffsets[number];

	debug("CometEngine::playVoice() size = %d", size);


	/* The VOC header's first byte is '\0' instead of a 'C' so we have to work around it */
	byte *readBuffer = new byte[size];
	_narFile->read(readBuffer, size);
	readBuffer[0] = 'C';

	Common::MemoryReadStream vocStream(readBuffer, size, DisposeAfterUse::YES);

	Audio::AudioStream *stream = Audio::makeVOCStream(&vocStream, Audio::FLAG_UNSIGNED, DisposeAfterUse::NO);
	_mixer->playStream(Audio::Mixer::kSpeechSoundType, &_voiceHandle, stream);

}

int CometEngine::checkLinesSub(int fileNumber, int scriptNumber) {
	
	if (scriptNumber == -1) {
	    _fileNumber = -1;
	    return 0;
	}
	
	_scriptNumber = scriptNumber;
	_fileNumber = fileNumber;
	
	SceneObject *sceneObject = getSceneObject(0);
	
	if (sceneObject->direction != 1 && sceneObject->direction != 3) {
		int x, y, x2, y2;

	    sceneObject->value6 = 4;

	    getPortalRect(sceneObject->linesIndex, x, y, x2, y2);
	    if (x2 == 318)
	        x2 = 319;
	        
        sceneObject->value5 = 8;

		if (sceneObject->direction == 2) {
		    sceneObject->x5 = 0;
		    sceneObject->x6 = x2;
		    sceneObjectUpdateDirection2(0, 319, sceneObject->y);
		} else if (sceneObject->direction == 4) {
		    sceneObject->x5 = x;
		    sceneObject->x6 = 319;
		    sceneObjectUpdateDirection2(0, 0, sceneObject->y);
		}

		sceneObject->walkStatus &= 0xFFFB;

	}
	
	return 1;
	
}

uint16 CometEngine::rectInSceneItem(const Common::Rect &rect) {
	for (int i = 0; i < _sceneItems.size(); i++) {
	    if (_sceneItems[i].active) {
	        Common::Rect itemRect(_sceneItems[i].x - 8, _sceneItems[i].y - 8, _sceneItems[i].x + 8, _sceneItems[i].y + 8);
	        if (rectCompare(rect, itemRect)) {
	            return 0x500 | i;
			}
		}
	}
	return 0;
}

void CometEngine::setTextEx(int index, byte *textBuffer) {

    _sceneObjectIndex = 0;
    _textColor = 21;
    _narSubIndex = index;
    setText(getTextEntry(index, textBuffer));
    _textFlag2 = true;
    _flag03 = true;

}

void CometEngine::drawLineOfSight() {
	if (_itemInSight) {
	    int x = _sceneObjects[0].x;
	    int y = _sceneObjects[0].y - 35;
	    switch (_itemDirection) {
        case 1:
            y--;
            break;
	 	case 2:
	 	    x += 4;
	 	    break;
		case 3:
		    y++;
		    break;
		case 4:
		    x -= 5;
		    break;
		}
        drawDottedLine(x, y, _itemX + randomValue(3) - 1, _itemY + randomValue(3) - 1, 7);
	}
}

void CometEngine::invUseItem() {

	for (int index = 0; index < 256; index++) {
	    if (_scriptVars3[index] == 2)
	        _scriptVars3[index] = 1;
	}
	
	if (_invActiveItem != -1) {
	    if (_scriptVars3[_invActiveItem] == 1)
	        _scriptVars3[_invActiveItem] = 2;
	}

}

int CometEngine::checkCollisionWithRoomBounds(const Common::Rect &rect, int direction) {

	int x, y, x2, y2, y3, y4, result;
	
	result = 0;

	x = rect.left;
	y = rect.top;
	x2 = rect.right;
	y2 = rect.bottom;

	if (x < 0)
	    x = 0;

	if (x2 > 319)
	    x2 = 319;

	y3 = _xBuffer[x];
	y4 = _xBuffer[x2];
	
	switch (direction) {
	case 1:
	    if (y <= y3 || y <= y4)
	        result = 0x100;
	    break;
	case 2:
	    if (y4 >= y || x2 == 319)
	        result = 0x100;
	    break;
	case 4:
	    if (y3 >= y || x == 0)
	        result = 0x100;
	    break;
	default:
	    // Nothing
	    break;
	}
	
	if (y2 > 199)
	    result = 0x200;

	return result;

}

int CometEngine::checkCollisionWithBlockingRects(Common::Rect &rect) {

	for (int index = 0; index < _blockingRects.size(); index++) {
	    _blockingTestRect = _blockingRects[index];
	    if (_blockingRects[index].left != _blockingRects[index].right) {
	        if (rectCompare(_blockingTestRect, rect)) {
	            return index | 0x300;
			}
		}
	}
	
	return 0;

}

int CometEngine::checkCollisionWithActors(int skipIndex, Common::Rect &rect) {

	for (int index = 0; index < 11; index++) {
	    SceneObject *sceneObject = getSceneObject(index);
	    if (index != skipIndex && sceneObject->flag != 0 && sceneObject->value5 != 8) {
            _blockingTestRect.left = sceneObject->x - sceneObject->deltaX;
            _blockingTestRect.top = sceneObject->y - sceneObject->deltaY;
            _blockingTestRect.right = sceneObject->x + sceneObject->deltaX;
            _blockingTestRect.bottom = sceneObject->y;
			if (rectCompare(rect, _blockingTestRect)) {
			    return index | 0x600;
			}
		}
	}
	
	return 0;

}

uint16 CometEngine::checkCollision(int index, int x, int y, int deltaX, int deltaY, int direction) {

	uint16 collisionType = 0;
	Common::Rect rect;
	
	rect.left = x - deltaX;
	rect.top = y - deltaY;
	rect.right = x + deltaX;
	rect.bottom = y;
	
	collisionType = checkCollisionWithRoomBounds(rect, direction);
	if (collisionType != 0) {
	    uint16 portalCollision = checkCollisionWithScenePortals(rect, direction);
	    if (portalCollision != 0)
	        collisionType = portalCollision;
	} else {
	    collisionType = checkCollisionWithBlockingRects(rect);
	    if (collisionType == 0)
	        collisionType = checkCollisionWithActors(index, rect);
	}

	debug("CometEngine::checkCollision() collisionType = %02X", collisionType);

    return collisionType;

}

void CometEngine::initStaticObjectRects() {

	byte *sec00 = _staticObjects->getSubSection(0, 0);
	int rectCount = sec00[1];
	
	sec00 += 2;

    _blockingRects.clear();
	
	for (int index = 0; index < rectCount; index++) {

		int section = sec00[0];
		sec00 += 2;
		
		int subSection = READ_LE_UINT16(sec00);
		sec00 += 2;
		
		int x = READ_LE_UINT16(sec00) / 2;
        sec00 += 2;
        
        int y = READ_LE_UINT16(sec00);
        sec00 += 2;
        
        byte *subSec = _staticObjects->getSubSection(section, subSection & 0x7FFF) - 2;
        
        int subX = subSec[0] / 2;

        if (subX != 0) {
        	int blockX, blockY, blockX2, blockY2;
            if (section == 0) {
				blockX = x - subX;
			} else {
			    blockX = x;
			}
			blockY = y - ( (((subSec[1] >> 4) & 3) + 1) << 2 ); // FIXME
			blockX2 = x + subX;
			blockY2 = y;
			addBlockingRect(blockX, blockY, blockX2, blockY2);
		}

	}

}

uint16 CometEngine::handleCollision(SceneObject *sceneObject, int index, uint16 collisionType) {

	int result = 0;
	
	sceneObject->value5 = (collisionType >> 8) & 0xFF;
	sceneObject->linesIndex = collisionType & 0xFF;

	/*
	//DEBUG
	if (sceneObject->value5 == 4) {
	    debug("sceneObject->value5 = %d!!!", sceneObject->value5);
	    _system->delayMillis(5000);
	}
	*/

	if (index == 0 && sceneObject->value5 == 4) {
		result = checkLinesSub(_linesArray[sceneObject->linesIndex].fileNumber, _linesArray[sceneObject->linesIndex].scriptNumber);
	}
	
	if (result == 0) {
        sceneObjectSetDirectionAdd(sceneObject, 0);
        sceneObjectUpdate02(sceneObject);
	}

	return result;

}

void CometEngine::handleInventory() {

}

void CometEngine::handleSceneChange(int scriptNumber, int fileNumber) {

	const int directionArray[] = {0, 3, 4, 1, 2};

	int direction = 1;
	int x = 160, x2 = 160, y = 190, y2 = 190;
	SceneObject *sceneObject = getSceneObject(0);
	
	for (int lineIndex = 0; lineIndex < _linesArray.size(); lineIndex++) {
	    LineItem *lineItem = &_linesArray[lineIndex];
	    if (lineItem->scriptNumber == scriptNumber && lineItem->fileNumber == fileNumber) {
            direction = directionArray[lineItem->directionIndex];
			if (sceneObject->direction == direction) {
			    getPortalRect(lineIndex, x, y, x2, y2);
			    break;
			}
		}
	}
	
	sceneObject->x = (x2 - x) / 2 + x;
	sceneObject->y = (y2 - y) / 2 + y;
	sceneObject->direction = direction;
	sceneObjectSetAnimNumber(sceneObject, direction - 1);
	
	// TODO: scene change effects
	
	loadSceneBackground();
	
	/* TODO
	if (_paletteMode == 0) {
	    buildPalette(_ctuPal, _palette, _palValue);
	    setFullPalette(_palette);
	}
	*/

}

void CometEngine::sceneObjectDirection2(int index, SceneObject *sceneObject) {

	int x = sceneObject->x;
	int y = sceneObject->y;
	
	switch (sceneObject->direction) {
	case 1:
	case 3:
	    x = sceneObject->x2;
	    break;
	case 2:
	    if (sceneObject->y2 <= sceneObject->y) {
	    	y = Points_getY_sub_8419(x + sceneObject->deltaX, y - sceneObject->deltaY) +
				sceneObject->deltaY + 2;
		}
	    break;
	case 4:
	    if (sceneObject->y2 <= sceneObject->y) {
	    	y = Points_getY_sub_8477(x - sceneObject->deltaX, y - sceneObject->deltaY) +
				sceneObject->deltaY + 1;
		}
	    break;
	}
	
	sceneObjectUpdateDirection2(index, x, y);

}

} // End of namespace Comet

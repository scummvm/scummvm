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
#include "comet/music.h"

namespace Comet {

/* Script */

byte Script::loadByte() {
    return *ip++;
}

int16 Script::loadInt16() {
    int16 value = (int16)READ_LE_UINT16(ip);
    ip += 2;
    return value;
}

void Script::jump() {

	int16 ofs = (int16)READ_LE_UINT16(ip);

	debug("    jump: %d (%04X)", ofs, ofs);
	
    ip += ofs;
    
}

uint16 Script::loadVarValue() {
    int varIndex = loadInt16();
    int value = *_vm->getVarPointer(varIndex);
    return value;
}

uint16 Script::loadValue() {
    byte type = loadByte();
    switch (type) {
    case 11:
        return loadVarValue();
    case 12:
        return loadByte();
    default:
        return loadInt16();
	}
}

bool Script::evalBoolOp(int value1, int value2, int boolOp) {
    switch (boolOp) {
    case 0: // EQ
        return value1 == value2;
    case 1: // NEQ
        return value2 != value2;
    case 2: // GT
        return value1 > value2;
    case 3: // GTE
        return value1 >= value2;
    case 4: // LT
        return value1 < value2;
    case 5: // LTE
        return value1 <= value2;
    case 6: // AND
        return (value1 & value2) != 0;
    case 7: // OR
        return (value1 | value2) != 0;
    default:
        debug("Script::evalBoolOp()  Unknown bool operation code %d!", boolOp);
    }
    return false;
}

SceneObject *Script::object() const {
    assert( objectIndex >= 0 && objectIndex < 11 );
    return _vm->getSceneObject(objectIndex);
}


/* Script interpreter */

void CometEngine::initializeScript() {

    _scriptCount = READ_LE_UINT16(_scriptData) / 2;
    
    debug("CometEngine::initializeScript()  _scriptCount = %d", _scriptCount);
    
    for (int scriptNumber = 0; scriptNumber < _scriptCount; scriptNumber++)
        prepareScript(scriptNumber);

    _scripts[0]->status = 0;
    runScript(0);

}

void CometEngine::prepareScript(int scriptNumber) {

    Script *script = _scripts[scriptNumber];

    uint16 ofs = READ_LE_UINT16(_scriptData + scriptNumber * 2);

    script->ip = _scriptData + ofs;
    script->code = _scriptData + ofs;
    script->objectIndex = 0;
    script->status = kScriptPaused;
    script->scriptNumber = 0;
    script->counter = 0;

}

void CometEngine::runScriptSub1() {

	//printf("######## runScriptSub1()\n");

	int scriptNumber = _curScript->scriptNumber;
	Script *script = _scripts[scriptNumber];
	
	if ((script->status & 8) && script->scriptNumber == _curScriptNumber) {
	    script->status &= 0xF7;
	    script->scriptNumber = 0;
	    _curScript->status &= 0xF7;
	    _curScript->scriptNumber = 0;
	} else {
	    _scriptBreakFlag = true;
	}

}

void CometEngine::runScriptSub2() {

	//printf("######## runScriptSub2()\n");

	if (_curScript->scriptNumber > 0)
	    _curScript->scriptNumber--;

	if (_curScript->scriptNumber == 0) {
	    _curScript->status &= ~kScriptSleeping;
	} else {
		_scriptBreakFlag = true;
	}

}

void CometEngine::runScriptSub3() {

	debug("######## runScriptSub3()  objectIndex = %d", _curScript->objectIndex);

	if (!(_curScript->object()->walkStatus & 3) || _curScript->object()->flag == 0) {
	    _curScript->status &= ~kScriptWalking;
	    sceneObjectSetAnimNumber(_curScript->object(), 0);
	} else {
		_scriptBreakFlag = true;
	}

}

void CometEngine::runScriptSub4() {

	if (_curScript->object()->animFrameIndex + 1 == _curScript->object()->animFrameCount) {
	    _curScript->status &= ~kScriptAnimPlaying;
	} else {
		_scriptBreakFlag = true;
	}

}

void CometEngine::runScriptSub5() {

	if (_dialogRunning == 0) {
	    _curScript->status &= ~kScriptDialogRunning;
        _curScript->ip = _dialogItems[_dialogSelectedItemIndex].scriptIp;
        _curScript->jump();
	} else {
 		_scriptBreakFlag = true;
 	}

}

void CometEngine::runScriptSub6() {

	if (_textFlag2 == 0) {
	    _curScript->status &= ~kScriptTalking;
	    if (_sceneObjectIndex == 10) {
	        if (_animIndex != -1)
	            _sceneObjects[_animIndex].visible = true;
			_sceneObjects[10].flag = 0;
			_screenTransitionEffectFlag = true;
		} else if (_animIndex != -1) {
	    	SceneObject *sceneObject = getSceneObject(_sceneObjectIndex);
	    	sceneObjectSetAnimNumber(sceneObject, _animIndex);
	    	sceneObject->animSubIndex2 = _animSubIndex2;
	    	sceneObject->animFrameIndex = _animSubIndex;
	    	_animIndex = -1;
		}
	} else {
	    _scriptBreakFlag = true;
	}
	
}

void CometEngine::runScript(int scriptNumber) {

	//printf("CometEngine::runScript(%d)\n", scriptNumber);

    _curScriptNumber = scriptNumber;
    _curScript = _scripts[scriptNumber];

    _scriptBreakFlag = false;

	/*
	debug("%02d ", scriptNumber);
    if (_curScript->status & kScriptWalking)
        debug("kScriptWalking ", scriptNumber);
    if (_curScript->status & kScriptSleeping)
        debug("kScriptSleeping ", scriptNumber);
    if (_curScript->status & kScriptAnimPlaying)
        debug("kScriptAnimPlaying ", scriptNumber);
    if (_curScript->status & kScriptDialogRunning)
        debug("kScriptDialogRunning ", scriptNumber);
    if (_curScript->status & kScriptPaused)
        debug("kScriptPaused ", scriptNumber);
    if (_curScript->status & kScriptTalking)
        debug("kScriptTalking ", scriptNumber);
	debug("");

	*/

    if (_curScript->status & kScriptPaused)
        return;
        
    if (_curScript->status & 8)
        runScriptSub1();

    if (_curScript->status & kScriptSleeping)
        runScriptSub2();

    if (_curScript->status & kScriptWalking)
        runScriptSub3();

    if (_curScript->status & kScriptAnimPlaying)
        runScriptSub4();

    if (_curScript->status & kScriptDialogRunning)
        runScriptSub5();

    if (_curScript->status & kScriptTalking)
        runScriptSub6();

	//printf("%02d: _scriptBreakFlag = %d\n", scriptNumber, _scriptBreakFlag);

    // TODO: Put script functions into a nice array

    while (!_scriptBreakFlag) {
        byte funcIndex = *_curScript->ip++;

		debug("-----------------------------------------------   op %d", funcIndex);
        debug("%02d ", scriptNumber);

        switch (funcIndex) {
        case 0:
            // NOPs
            break;
        case 1:
            o1_sceneObjectSetDirection(_curScript);
            break;
        case 2:
            _scriptBreakFlag = true;
            break;
        case 3:
            o1_jump(_curScript);
            break;
        case 4:
        	o1_objectWalkToXAbs(_curScript);
            break;
        case 5:
        	o1_objectWalkToYAbs(_curScript);
            break;
		case 6:
		    o1_loop(_curScript);
            break;
        case 7:
            o1_objectSetPosition(_curScript);
            break;
        case 9:
            o1_sleep(_curScript);
            break;
        case 10:
            o1_if(_curScript);
            break;
		case 14:
		    o1_condJump2(_curScript);
            break;
		case 15:
		    o1_objectWalkToXRel(_curScript);
            break;
		case 16:
		    o1_objectWalkToYRel(_curScript);
            break;
        case 18:
            o1_setMouseFlags(_curScript);
            break;
		case 19:
		    o1_resetHeroDirectionChanged(_curScript);
		    break;
  		case 20:
  		    o1_sceneObjectSetDirectionTo(_curScript);
  		    break;
        case 21:
            o1_selectObject(_curScript);
            break;
        case 22:
            o1_initPoints(_curScript);
            break;
        case 23:
            o1_initLines(_curScript);
            break;
		case 25:
		    o1_addSceneItem1(_curScript);
		    break;
        case 27:
            o1_startScript(_curScript);
            break;
		case 28:
		    o1_pauseScript(_curScript);
            break;
        case 30:
            o1_playCutscene(_curScript);
            break;
        case 31:
            o1_setVar(_curScript);
            break;
		case 32:
		    o1_incVar(_curScript);
            break;
		case 33:
		    o1_subVar(_curScript);
		    break;
  		case 34:
  		    o1_setItemValue5To8(_curScript);
  		    break;
  		case 35:
  		    o1_setItemValue5To0(_curScript);
  		    break;
        case 36:
            o1_updateDirection2(_curScript);
            break;
		case 39:
		    o1_waitWhilePlayerIsInRect(_curScript);
		    break;
		case 40:
		    o1_waitUntilPlayerIsInRect(_curScript);
		    break;
        case 41:
            o1_freeMarcheEx(_curScript);
            break;
		case 42:
		    o1_setObjectClipX(_curScript);
            break;
		case 43:
		    o1_setObjectClipY(_curScript);
            break;
        case 44:
            o1_setGlobalScriptNumber(_curScript);
            break;
		case 45:
		    o1_setAnimValues(_curScript);
            break;
		case 47:
		    o1_setMarcheNumber(_curScript);
		    break;
		case 52:
		    o1_setZoomByItem(_curScript);
		    break;
		case 53:
		    o1_startDialog(_curScript);
		    break;
        case 56:
            o1_orVar(_curScript);
            break;
        case 58:
            o1_loadScene(_curScript);
            break;
        case 60:
            o1_addBlockingRect(_curScript);
            break;
		case 62:
		    o1_sub_A67F(_curScript);
		    break;
		case 63:
		    o1_sub_A64B(_curScript);
		    break;
		case 66:
		    o1_sub_A735(_curScript);
            break;
		case 68:
        	o1_removeBlockingRect(_curScript);
            break;
        case 69:
            o1_setSceneObjectColor(_curScript);
            break;
		case 70:
		    o1_setTextXY(_curScript);
            break;
        case 77:
            o1_playMusic(_curScript);
            break;
        case 79:
            o1_setRandomValue(_curScript);
            break;
		case 80:
		    o1_setFileNumber(_curScript);
		    break;
		case 82:
		    o1_dialog(_curScript);
		    break;
		case 84:
		    o1_addSceneItem2(_curScript);
		    break;
        case 87:
            o1_playAnim(_curScript);
            break;
        case 88:
            o1_sceneObjectSetAnimNumber(_curScript);
            break;
		case 89:
		    o1_sub_AD04(_curScript);
            break;
        case 90:
            o1_initSceneObject(_curScript);
            break;
        case 91:
            o1_loadMarche(_curScript);
            break;
        case 92:
            o1_setObjectVisible(_curScript);
            break;
        case 93:
            o1_paletteFadeIn(_curScript);
            break;
        case 94:
            o1_paletteFadeOut(_curScript);
            break;
        case 96:
            o1_setNarFileIndex(_curScript);
            break;
		case 98:
		    o1_deactivateSceneItem(_curScript);
		    break;
        case 99:
            o1_sample_2(_curScript);
            break;
		case 100:
		    o1_sample_1(_curScript);
            break;
        default:
            debug("CometEngine::runScript()  Unknown opcode %d", funcIndex);

            _system->delayMillis(5000);
            break;
        }

    }

}

void CometEngine::runAllScripts() {
    for (int scriptNumber = 1; scriptNumber < _scriptCount; scriptNumber++) {
        runScript(scriptNumber);
    }
}

int *CometEngine::getVarPointer(int varIndex) {

	if (varIndex < 1000) {
	    assert(_scriptVars1[varIndex]);
	    return _scriptVars1[varIndex];
	} else if (varIndex < 2000) {
	    return &_scriptVars2[varIndex - 1000];
	} else {
	    return &_scriptVars3[varIndex - 2000];
	}
	
}

SceneObject *CometEngine::getScriptSceneObject() {
    return getSceneObject(_curScript->objectIndex);
}

void CometEngine::objectWalkToXYAbs(Script *script, bool xyFlag) {
	
	int x, y;
	int newValue = script->loadByte();
	
	script->object()->directionChanged = 0;

	if (!xyFlag) {
	    x = newValue * 2;
		y = script->object()->y;
	} else {
		x = script->object()->x;
		y = newValue;
	}

	debug("objectWalkToXYAbs()  object: %d; old: %d, %d; new: %d, %d", script->objectIndex, script->object()->x, script->object()->y, x, y);

    if (sceneObjectUpdateDirection2(script->objectIndex, x, y)) {
        if (!xyFlag) {
        	script->object()->walkStatus |= 8;
		} else {
        	script->object()->walkStatus |= 0x10;
		}
		script->status |= kScriptWalking;
		_scriptBreakFlag = true;
	}
	
}

void CometEngine::objectWalkToXYRel(Script *script, bool xyFlag) {

	int x, y;
	int delta = script->loadByte();
	
	script->object()->directionChanged = 0;

	if (!xyFlag) {
	    x = _sceneObjects[0].x + delta;
	    y = script->object()->y;
	} else {
	    x = script->object()->x;
	    y = _sceneObjects[0].y + delta;
	}

	debug("objectWalkToXYRel()  object: %d; old: %d, %d; new: %d, %d", script->objectIndex, script->object()->x, script->object()->y, x, y);

	if (sceneObjectUpdateDirection2(script->objectIndex, x, y)) {
		if (!xyFlag) {
		    script->object()->walkStatus |= 8;
		} else {
		    script->object()->walkStatus |= 0x10;
		}
		script->status |= kScriptWalking;
		_scriptBreakFlag = true;
	}

}

// TODO: Decouple from Script
void CometEngine::o1_addSceneItem(Script *script, int paramType) {

	int itemIndex, x, y;
	
	if (paramType == 0) {
	    itemIndex = script->loadByte();
	} else {
	    itemIndex = script->loadInt16();
	}
	
	x = script->loadByte() * 2;
	y = script->loadByte();
	
	debug("o1_addSceneItem(%d, %d, %d)", itemIndex, x, y);
	
	SceneItem sceneItem;
	sceneItem.itemIndex = itemIndex;
	sceneItem.active = true;
	sceneItem.paramType = paramType;
	sceneItem.x = x;
	sceneItem.y = y;
	_sceneItems.push_back(sceneItem);

}

/* Script functions */

void CometEngine::o1_sceneObjectSetDirection(Script *script) {
    debug("o1_sceneObjectSetDirection");

    int direction = script->loadByte();
    script->object()->directionChanged = 0;
    sceneObjectSetDirection(script->object(), direction);

}

void CometEngine::o1_jump(Script *script) {
    debug("o1_jump()");
    
    script->jump();
}

void CometEngine::o1_objectWalkToXAbs(Script *script) {
	debug("o1_objectWalkToXAbs()");

	objectWalkToXYAbs(script, false);
}

void CometEngine::o1_objectWalkToYAbs(Script *script) {
	debug("o1_objectWalkToYAbs()");

	objectWalkToXYAbs(script, true);
}

void CometEngine::o1_loop(Script *script) {

    byte loopCount = script->ip[2];
    
    debug("o1_loop(%d)", loopCount);
    
    script->counter++;
    
    if (script->counter < loopCount) {
        script->jump();
    } else {
        script->counter = 0;
        script->ip += 3;
	}
    
}

void CometEngine::o1_objectSetPosition(Script *script) {

    int x = script->loadByte() * 2;
    int y = script->loadByte();

    debug("o1_objectSetPosition(%d, %d)", x, y);

    sceneObjectSetXY(script->objectIndex, x, y);

}

void CometEngine::o1_sleep(Script *script) {

    int sleepCount = script->loadByte();

    debug("o1_sleep(%d)", sleepCount);

    script->scriptNumber = sleepCount;
    script->status |= kScriptSleeping;
    _scriptBreakFlag = true;
    
}

void CometEngine::o1_if(Script *script) {

    uint16 value1 = script->loadVarValue();
    byte boolOp = script->loadByte();
    uint16 value2 = script->loadValue();

	const char* boolOps[] = {"==", "!=", ">", ">=", "<", "<=", "&", "|"};
    debug("o1_if %d %s %d", value1, boolOps[boolOp], value2);

    if (script->evalBoolOp(value1, value2, boolOp))
        script->ip += 2;
    else
        script->jump();

}

void CometEngine::o1_condJump2(Script *script) {
	if (!o1_Sub_rectCompare01(script)) {
	    script->jump();
	} else {
	    script->ip += 2;
	}
}

void CometEngine::o1_objectWalkToXRel(Script *script) {
	debug("o1_objectWalkToXRel()");

    objectWalkToXYRel(script, false);
}

void CometEngine::o1_objectWalkToYRel(Script *script) {
	debug("o1_objectWalkToYRel()");

    objectWalkToXYRel(script, true);
}

void CometEngine::o1_setMouseFlags(Script *script) {

    int flagIndex = script->loadByte();
    
    debug("o1_setMouseFlags(%d)", flagIndex);

    if (flagIndex == 0) {
        _mouseCursor2 = 0;
        _mouseFlag = 15;
        sceneObjectResetDirectionAdd(getSceneObject(0));
    } else {
        const int constFlagsArray[5] = {0, 1, 8, 2, 4};
        _mouseFlag |= constFlagsArray[flagIndex];
    }
    
}

void CometEngine::o1_resetHeroDirectionChanged(Script *script) {
	debug("o1_resetHeroDirectionChanged()");
	
    resetHeroDirectionChanged();
}

void CometEngine::o1_sceneObjectSetDirectionTo(Script *script) {

	SceneObject *playerObject = getSceneObject(0);
	
	int direction = calcDirection( script->object()->x, script->object()->y, playerObject->x, playerObject->y );
	script->object()->directionChanged = 0;
	sceneObjectSetDirection(script->object(), direction);
	
}

void CometEngine::o1_selectObject(Script *script) {

    int objectIndex = script->loadByte();
    
    debug("o1_selectObject(%d)", objectIndex);
    
    script->objectIndex = objectIndex;
    
}

void CometEngine::o1_initPoints(Script *script) {
    debug("o1_initPoints");

    initPoints(script->ip);
    script->ip += *script->ip * 2 + 1;

}

void CometEngine::o1_initLines(Script *script) {
    debug("o1_initLines");

    initLines(script->ip);
    script->ip += *script->ip * 5 + 1;

}

void CometEngine::o1_addSceneItem1(Script *script) {
    o1_addSceneItem(script, 0);
}

void CometEngine::o1_startScript(Script *script) {

    int scriptNumber = script->loadByte();

    debug("o1_startScript(%d)", scriptNumber);

    if (scriptNumber < _scriptCount) {
        prepareScript(scriptNumber);
        _scripts[scriptNumber]->status &= ~kScriptPaused;
    }

}

void CometEngine::o1_pauseScript(Script *script) {

    int scriptNumber = script->loadByte();

    debug("o1_pauseScript(%d)", scriptNumber);

    _scripts[scriptNumber]->status |= kScriptPaused;

}

void CometEngine::o1_playCutscene(Script *script) {

	int fileIndex = script->loadByte();
	int indexSubStart = script->loadByte();
	int index = script->loadInt16();
	int counterMax = script->loadByte();
	int cutsceneCounter2 = script->loadByte();
	
	//TODO
	//playCutscene( fileIndex, indexSubStart, index, counterMax, cutsceneCounter2, script->ip );
	
	script->ip += cutsceneCounter2 * 3;

}

void CometEngine::o1_setVar(Script *script) {

    int varIndex = script->loadInt16();
    int value = script->loadValue();

    debug("o1_setVar(%d, %d)", varIndex, value);

    int *varPtr = getVarPointer(varIndex);
    *varPtr = value;
    
}

void CometEngine::o1_incVar(Script *script) {

    int varIndex = script->loadInt16();
    int value = script->loadValue();

    debug("o1_incVar(%d, %d)", varIndex, value);

    int *varPtr = getVarPointer(varIndex);
    *varPtr += value;

}

void CometEngine::o1_subVar(Script *script) {

    int varIndex = script->loadInt16();
    int value = script->loadValue();

    debug("o1_subVar(%d, %d)", varIndex, value);

    int *varPtr = getVarPointer(varIndex);
    *varPtr -= value;

}

void CometEngine::o1_setItemValue5To8(Script *script) {

    debug("o1_setItemValue5To8()");

	script->object()->value5 = 8;
}

void CometEngine::o1_setItemValue5To0(Script *script) {

    debug("o1_setItemValue5To0()");

	script->object()->value5 = 0;
}

void CometEngine::o1_updateDirection2(Script *script) {

    int x = script->loadByte() * 2;
    int y = script->loadByte();

    debug("o1_updateDirection2(%d, %d)", x, y);
    // _system->delayMillis(1000);
    
    script->object()->directionChanged = 0;
    
    if (sceneObjectUpdateDirection2(script->objectIndex, x, y)) {
        script->status |= kScriptWalking;
        _scriptBreakFlag = true;
    }

}

void CometEngine::o1_setGlobalScriptNumber(Script *script) {

    int scriptNumber = script->loadByte();

    debug("o1_setGlobalScriptNumber(%d)", scriptNumber);

    if (scriptNumber == 0xFF) {
        _scriptNumber = -1;
    } else {
        _scriptNumber = scriptNumber;
    }

}

void CometEngine::o1_setAnimValues(Script *script) {

    int animIndex = script->loadByte();
    int animFrameIndex = script->loadByte();

    debug("o1_setAnimValues(%d, %d)", animIndex, animFrameIndex);

    script->object()->animIndex = animIndex;
    script->object()->animFrameIndex = animFrameIndex;
    script->object()->animSubIndex2 = animFrameIndex;
    script->object()->directionChanged = 2;
    
}

void CometEngine::o1_setMarcheNumber(Script *script) {
    _marcheNumber = script->loadByte();
}

void CometEngine::o1_setZoomByItem(Script *script) {

	int objectIndex = script->loadByte();
	_screenZoomFactor = script->loadByte();

	SceneObject *sceneObject = getSceneObject(objectIndex);
	
	_screenZoomXPos = sceneObject->x;
	_screenZoomYPos = sceneObject->y;

}

void CometEngine::o1_startDialog(Script *script) {

	int dialogItemCount, textOfs;
	byte *textBuffer;

    resetTextValues();
    
    _dialogTextSubIndex = script->loadInt16();
    
    textOfs = 0x1C;
    textBuffer = _textBuffer1;
    WRITE_LE_UINT32(textBuffer, textOfs);
    
    if (_dialogTextSubIndex != -1) {
        textOfs += loadString(_narFileIndex + 3, _dialogTextSubIndex, _textBuffer1 + textOfs);
	}
	
	_dialogTextX = script->loadByte() * 2;
	_dialogTextY = script->loadByte();
	
	dialogItemCount = script->loadByte();
	
	_dialogItems.clear();
	
	for (int index = 0; index < dialogItemCount; index++) {
		DialogItem dialogItem;
		
		dialogItem.index = script->loadInt16();
		
  		WRITE_LE_UINT32(textBuffer + (index + 1) * 4, textOfs);
  		
  		textOfs += loadString(_narFileIndex + 3, dialogItem.index, _textBuffer1 + textOfs );
  		
  		dialogItem.text = getTextEntry(index + 1, _textBuffer1);
  		
  		dialogItem.scriptIp = script->ip;
  		script->ip += 2;

        _dialogItems.push_back(dialogItem);
  		
	}

	if (_dialogItems[0].index == _dialogTextSubIndex)
	    _dialogTextSubIndex = -1;
	    
    _dialogSelectedItemIndex2 = -1;
    _dialogSelectedItemIndex = 0;
    _dialogRunning = true;
    script->status |= kScriptDialogRunning;
    _scriptBreakFlag = true;
    drawDialogTextBubbles();
    //TODO: waitForKey();
    
}

void CometEngine::o1_waitWhilePlayerIsInRect(Script *script) {

	debug("o1_waitWhilePlayerIsInRect(%d, %d, %d, %d)", script->x, script->y, script->x2, script->y2);

	//DEBUG
	fillRect(script->x, script->y, script->x2, script->y2, 60);

    if (isPlayerInRect(script->x, script->y, script->x2, script->y2)) {
    	script->ip--;
	    _scriptBreakFlag = true;
	}

}

void CometEngine::o1_waitUntilPlayerIsInRect(Script *script) {

	script->x = script->loadByte() * 2;
	script->y = script->loadByte();
	script->x2 = script->loadByte() * 2;
	script->y2 = script->loadByte();

	debug("o1_waitUntilPlayerIsInRect(%d, %d, %d, %d)", script->x, script->y, script->x2, script->y2);

	//DEBUG
	fillRect(script->x, script->y, script->x2, script->y2, 70);


	if (!isPlayerInRect(script->x, script->y, script->x2, script->y2)) {
	    script->ip -= 5;
	    _scriptBreakFlag = true;
	}

}

void CometEngine::o1_freeMarcheEx(Script *script) {
    debug("o1_freeMarcheEx");

    if (script->objectIndex != 0) {
	    script->object()->flag = 0;
		if (script->object()->marcheIndex != -1)
        	freeMarcheEx(script->object());
    }

}

void CometEngine::o1_setObjectClipX(Script *script) {
	
	int x5 = script->loadByte() * 2;
	int x6 = script->loadByte() * 2;

    debug("o1_setObjectClipX(%d, %d)", x5, x6);
    
    script->object()->x5 = x5;
    script->object()->x6 = x6;

}

void CometEngine::o1_setObjectClipY(Script *script) {

	int y5 = script->loadByte();
	int y6 = script->loadByte();

    debug("o1_setObjectClipY(%d, %d)", y5, y6);

    script->object()->y5 = y5;
    script->object()->y6 = y6;

}

void CometEngine::o1_orVar(Script *script) {
    debug("o1_orVar");

    int varIndex = script->loadInt16();
    int value = script->loadValue();
    int *varPtr = getVarPointer(varIndex);
    *varPtr |= value;
    
}

void CometEngine::o1_loadScene(Script *script) {

    _backgroundFileIndex = script->loadByte() * 2;

    debug("o1_loadScene(%d)", _backgroundFileIndex);

    initSceneBackground();

}

void CometEngine::o1_addBlockingRect(Script *script) {

    int x = script->loadByte();
    int y = script->loadByte();
    int x2 = script->loadByte();
    int y2 = script->loadByte();

    debug("o1_addBlockingRect(%d,%d,%d,%d)", x, y, x2, y2);

    addBlockingRect(x, y, x2, y2);

}

void CometEngine::o1_sub_A67F(Script *script) {

	int objectIndex = script->loadByte();

	if (_cmdTalk && rectCompare02(0, objectIndex, 40, 40)) {
	    script->ip += 2;
	    _cmdTalk = false;
	} else {
	    script->jump();
	}

}

void CometEngine::o1_sub_A64B(Script *script) {

	debug("o1_sub_A64B()");

	if (_cmdTalk) {
		if (o1_Sub_rectCompare01(script)) {
		    script->ip += 2;
		    _cmdTalk = false;
		} else {
		    script->jump();
		}
	} else {
		script->ip += 4;
		script->jump();
	}

}

bool CometEngine::o1_Sub_rectCompare01(Script *script) {

	SceneObject *sceneObject = getSceneObject(0);

	script->x = script->loadByte() * 2;
	script->y = script->loadByte();
	script->x2 = script->loadByte() * 2;
	script->y2 = script->loadByte();
	
	//DEBUG
	fillRect(script->x, script->y, script->x2, script->y2, 50);
	
	
	Common::Rect rect1(script->x, script->y, script->x2, script->y2);
	Common::Rect rect2(
		sceneObject->x - sceneObject->deltaX,
		sceneObject->y - sceneObject->deltaY,
		sceneObject->x + sceneObject->deltaX,
		sceneObject->y);
	
	return rectCompare(rect1, rect2);

}

void CometEngine::o1_sub_A735(Script *script) {
	// LOOK AT handler

	debug("o1_sub_A735()");

	if (_cmdLook) {
		if (o1_Sub_rectCompare01(script)) {
		    script->ip += 2;
		    _cmdLook = false;
		} else {
		    script->jump();
		}
	} else {
	    script->ip += 4;
	    script->jump();
	}

}

void CometEngine::o1_removeBlockingRect(Script *script) {

	int x = script->loadByte() * 2;
	int y = script->loadByte();
	
	for (int i = _blockingRects.size() - 1; i >= 0; i--) {
	    if (_blockingRects[i].left == x && _blockingRects[i].top == y) {
	        _blockingRects.remove_at(i);
	        break;
		}
	}

}

void CometEngine::o1_setSceneObjectColor(Script *script) {
    debug("o1_setSceneObjectColor");

    script->object()->color = script->loadByte();
    
}

void CometEngine::o1_setTextXY(Script *script) {

    int textX = script->loadByte() * 2;
    int textY = script->loadByte();

    debug("o1_setTextXY(%d, %d)", textX, textY);

    script->object()->textX = textX;
    script->object()->textY = textY;
    
}

void CometEngine::o1_playMusic(Script *script) {

    int fileIndex = script->loadByte();

    debug("o1_playMusic(%d)", fileIndex);

    if (fileIndex != 0xFF) {
        //TODO: playMusic(fileIndex);
        _music->playMusic(fileIndex);
    } else {
        //TODO: musicFadeDown();
        _music->stopMusic();
    }

}

void CometEngine::o1_setRandomValue(Script *script) {
	debug("o1_setRandomValue()");
    _scriptRandomValue = randomValue(script->loadByte());
}

void CometEngine::o1_setFileNumber(Script *script) {
    _fileNumber = script->loadByte();
    debug("o1_setFileNumber(%d)", _fileNumber);
    _scriptBreakFlag = true;
}

void CometEngine::o1_dialog(Script *script) {

    int objectIndex = script->loadByte();
    int narSubIndex = script->loadInt16();
    int animNumber = script->loadByte();

    debug("o1_dialog(%d, %d, %d)", objectIndex, narSubIndex, animNumber);

    textProc2(objectIndex, narSubIndex, animNumber);

}

void CometEngine::o1_addSceneItem2(Script *script) {
    o1_addSceneItem(script, 1);
}

void CometEngine::o1_playAnim(Script *script) {
    debug("o1_playAnim");

    o1_sceneObjectSetAnimNumber(script);
    script->status |= kScriptAnimPlaying;
    _scriptBreakFlag = true;

}

void CometEngine::o1_sceneObjectSetAnimNumber(Script *script) {

    int animIndex = script->loadByte();

    debug("o1_sceneObjectSetAnimNumber(%d)", animIndex);

    sceneObjectSetAnimNumber(script->object(), animIndex);
    script->object()->directionChanged = 2;

}

void CometEngine::o1_sub_AD04(Script *script) {

	int objectIndex = script->loadByte();
	int narSubIndex = script->loadInt16();
	int animNumber = script->loadByte();
	int fileIndex = script->loadByte();
	
    debug("o1_sub_AD04(%d, %d, %d, %d)", objectIndex, narSubIndex, animNumber, fileIndex);
    //_system->delayMillis(5000);

	int marcheIndex = loadMarche(_marcheNumber, fileIndex);
	sceneObjectInit(10, marcheIndex);
	
	if (objectIndex != -1) {
		_sceneObjects[10].textX = 0;
		_sceneObjects[10].textY = 160;
		_sceneObjects[10].color = getSceneObject(objectIndex)->color;
	}
	
	_marcheNumber = 0;
	sceneObjectSetXY(10, 0, 199);
	textProc2(10, narSubIndex, animNumber);
	_animIndex = objectIndex;
	_screenTransitionEffectFlag = true;

}

void CometEngine::o1_initSceneObject(Script *script) {
    debug("o1_initSceneObject");

    o1_selectObject(script);

    if (script->objectIndex != 0) {
        sceneObjectInit(script->objectIndex, -1);
    }

}

void CometEngine::o1_loadMarche(Script *script) {

    int fileIndex = script->loadByte();
    
    debug("o1_loadMarche(%d)", fileIndex);

    freeMarcheEx(script->object());
    
    script->object()->marcheIndex = loadMarche(_marcheNumber, fileIndex);
	_marcheNumber = 0;
    
}

void CometEngine::o1_setObjectVisible(Script *script) {
	int visible = script->loadByte();
    debug("o1_setObjectVisible(%d)", visible);
    script->object()->visible = visible;

}

void CometEngine::o1_paletteFadeIn(Script *script) {
    _paletteValue = script->loadByte();
    debug("o1_paletteFadeIn(%d)", _paletteValue);
    _paletteMode = 1;

}

void CometEngine::o1_paletteFadeOut(Script *script) {
    _paletteValue = script->loadByte();
    debug("o1_paletteFadeOut(%d)", _paletteValue);
    _paletteMode = 2;
}

void CometEngine::o1_setNarFileIndex(Script *script) {

    _narFileIndex = script->loadByte();

    debug("o1_setNarFileIndex(%d)", _narFileIndex);

    openVoiceFile(_narFileIndex);
    
}

void CometEngine::o1_deactivateSceneItem(Script *script) {

	int itemIndex = script->loadByte();

	int index = 0;
	while (index < _sceneItems.size()) {
		if (_sceneItems[index].itemIndex == itemIndex) {
		    _sceneItems.remove_at(index);
		} else {
		    index++;
		}
	}

}

void CometEngine::o1_sample_2(Script *script) {
    debug("o1_sample_2");

    int narFileIndex = script->loadByte();
    
    //TODO: seg010:074A
    
}

void CometEngine::o1_sample_1(Script *script) {
    debug("o1_sample_1");

    int narFileIndex = script->loadByte();
    int value = script->loadByte();
    
	//TODO


}

} // End of namespace Comet

//***************************************************************************
//
//  Copyright (c) 2000 - 2006 Intel Corporation
//
//  Licensed under the Apache License, Version 2.0 (the "License");
//  you may not use this file except in compliance with the License.
//  You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
//  Unless required by applicable law or agreed to in writing, software
//  distributed under the License is distributed on an "AS IS" BASIS,
//  WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
//  See the License for the specific language governing permissions and
//  limitations under the License.
//
//***************************************************************************

// Modified for ScummVM: only the contexts shared with W3D are left

#ifndef IFXACCONTEXT_H__
#define IFXACCONTEXT_H__

#include "common/scummsys.h"

namespace Director {

//***************************************************************************
//  Constants
//***************************************************************************

static const uint32 uACStaticFull = 0x00000400;
static const uint32 uACMaxRange = uACStaticFull + 0x00003FFF;

// BlockType_MotionCompressed = 0xFFFFFF64;
static const uint32 uACContextMotionSignTime = 1;
static const uint32 uACContextMotionDiffTime = 2;
static const uint32 uACContextMotionSignDisplacement = 3;
static const uint32 uACContextMotionDiffDisplacement = 4;
static const uint32 uACContextMotionSignRotation = 5;
static const uint32 uACContextMotionDiffRotation = 6;
static const uint32 uACContextMotionSignScale = 7;
static const uint32 uACContextMotionDiffScale = 8;

} // End of namespace Director

#endif // IFXACCONTEXT_H__

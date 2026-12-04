/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, version 3 of the License.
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

/*
 * Based on G-Engine (https://github.com/kromenak/gengine),
 * Copyright (C) Clark Kromenaker and the G-Engine contributors.
 */

//
//  SheepScanner.h
//  GEngine
//
//  Created by Clark Kromenaker on 7/23/17.
//
#ifndef GK3_ENGINE_SHEEP_COMPILER_SHEEPSCANNER_H
#define GK3_ENGINE_SHEEP_COMPILER_SHEEPSCANNER_H


#if !defined(yyFlexLexerOnce)
#include <FlexLexer.h>
#endif

#include "gk3/Engine/Sheep/Compiler/sheep.tab.h"
#include "location.hh"

namespace GK3 {

class SheepScanner : public yyFlexLexer
{
public:
    SheepScanner(std::istream *in) : yyFlexLexer(in) { }

    char* GetYYText() { return yytext; }

    // YY_DECL is defined in the Flex source file (Sheep.l)
    // The method body is created by Flex in lex.yy.cc.
    Sheep::Parser::symbol_type yylex(SheepScanner& scanner, SheepCompiler& compiler, SheepScriptBuilder& builder);

private:
    Sheep::Parser::semantic_type *yylval = nullptr;
    Sheep::Parser::location_type loc;
};

} // namespace GK3

#endif

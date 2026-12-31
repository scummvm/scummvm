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
 *
 * This file is dual-licensed.
 * In addition to the GPLv3 license mentioned above, this code is also
 * licensed under LGPL 2.1. See LICENSES/COPYING.LGPL file for the
 * full text of the license.
 *
 */

#ifndef GOB_PREGOB_ONCEUPON_TEXT_CORRECTIONS_H
#define GOB_PREGOB_ONCEUPON_TEXT_CORRECTIONS_H

#include "gob/detection/detection.h"

namespace Gob {

namespace OnceUpon {

struct BrokenString {
	const char *wrong;
	const char *correct;
};

// Match complete source lines, including every language row in ANM files.
static const BrokenString kBrokenTXTStrings[] = {
	// French
	{ "Dessin\202 par Kaki"          , "Dessin\202 par Kaki,"         },
	// German
	{ "in man in Ruhe lebte."        , "in dem man in Ruhe lebte."    },
	{ "Zeichungen von Kaki,"         , "Zeichnungen von Kaki,"        },
	{ "die es in seine Wachtr\204ume", "die es in seine Tagtr\204ume" },
	{ "   Spielerfahrung"            , "    Spielerfahren"            },
	{ "  Fortgeschrittene"           , "  Fortgeschritten"            },
	{ "die Vespe"                    , "die Wespe"                    },
	{ "das Rhinoceros"               , "das Rhinozeros"               },
	{ "die Heusschrecke"             , "die Heuschrecke"              },
	{ "Das, von Drachen gebrachte"   , "Das vom Drachen gebrachte"    },
	{ "Am Waldesrand es sieht"       , "Am Waldesrand sieht es"       },
	{ " das Kind den Palast."        , "das Kind den Palast."         },
	{ "Am Waldessaum sieht"          , "Am Waldesrand sieht"          },
	{ "tipp auf ESC!"                , "dr\201cke ESC!"               },
	{ "Wohin fliegt der Drachen?"    , "Wohin fliegt der Drache?"     },
	// English
	{ "Illustrated by Kaki"          , "Illustrated by Kaki,"         },
	{ "the child reaches the far"    , "The child reaches the far"    },
	{ "If not press any key."        , "If not, press any key."       },
	// Spanish
	{ "Gr\240ficos: Kaki"            , "Gr\240ficos: Kaki,"           },
	// Italian
	{ "Disegnato da Kaki"            , "Disegnato da Kaki,"           },
	{ "Confermi la tua scelta,"      , "Confermi la tua scelta?"      },
	{ "preme ESC!"                   , "premi ESC!"                   }
};

struct BrokenGCTString {
	const char *resource;
	GameType game;
	uint item;
	uint16 line;
	const char *wrong;
	const char *correct;
};

// Correct phrases before expanding house and player names.
static const BrokenGCTString kBrokenGCTPhrases[] = {
	{ "mefait.gca", kGameTypeNone, 9, 0, "raise the drawbridge", "lower the drawbridge" },
	{ "mefait.gca", kGameTypeBabaYaga, 15, 5, "ti find", "to find" },
	{ "mefait.gca", kGameTypeNone, 16, 3, "some where", "somewhere" },
	{ "mefait.gca", kGameTypeNone, 19, 1, "parents'dwelling", "parents' dwelling" },
	{ "mefait.gct", kGameTypeNone, 11, 1, "Soit sage", "Sois sage" },
	{ "choix.gcg", kGameTypeAbracadabra, 2, 0, "Der Drachen", "Der Drache" },
	{ "mefait.gcg", kGameTypeAbracadabra, 9, 1, "under Schlo\341", "unser Schlo\341" },
	{ "mefait.gcg", kGameTypeAbracadabra, 12, 0, "Deihen", "Deinen" },
	// Baba Yaga awards a dagger at home and a sword in the castle.
	{ "mefait.gcg", kGameTypeBabaYaga, 15, 1, "Zauberdegen", "Zauberdolch" },
	{ "mefait.gcg", kGameTypeBabaYaga, 15, 2, "Degen", "Dolch" },
	{ "mefait.gcg", kGameTypeBabaYaga, 16, 2, "Degen", "Dolch" },
	{ "mefait.gcg", kGameTypeBabaYaga, 19, 0, "Zauberdegen", "Zauberdolch" },
	{ "mechant1.gcg", kGameTypeBabaYaga, 5, 1, "Das eklige", "Der eklige" },
	{ "mechant1.gcg", kGameTypeAbracadabra, 8, 2, "der Degen", "die Zauberfackel" },
	{ "final.gcg", kGameTypeNone, 0, 3, "einziges", "einzigen" },
	// Forest item 4 describes contact that injured the child.
	{ "foretm.gca", kGameTypeNone, 4, 2, "nicked", "touched" },
	{ "foretm.gcg", kGameTypeAbracadabra, 4, 2, "getroffen", "ber\201hrt" }
};

// Require a complete chunk for punctuation, spacing and page breaks.
static const BrokenGCTString kBrokenGCTChunks[] = {
	{ "choix.gcg", kGameTypeAbracadabra, 2, 0, ",", "" },
	{ "mefait.gcg", kGameTypeAbracadabra, 9, 0,
		"\"Du wirst allein im Schol\341 bleiben. Lasse niemanden die Zugbr\201cke runter!\"",
		"\"Du wirst allein im Schlo\341 bleiben. Lasse die Zugbr\201cke f\201r niemanden herunter!\"" },
	{ "mefait.gcg", kGameTypeAbracadabra, 17, 0, "!", "!\"" },
	{ "mefait.gcg", kGameTypeBabaYaga, 9, 0,
		"\"Du wirst allein im Sclo\341 bleiben. Lasse niemanden die Zugbr\201cke auf!\"",
		"\"Du wirst allein im Schlo\341 bleiben. Lasse die Zugbr\201cke f\201r niemanden herunter!\"" },
	{ "choix.gci", kGameTypeAbracadabra, 4, 0, "gli signori", "i signori" },
	{ "mefait.gca", kGameTypeNone, 0, 1, "in his parents'", "in his parents' " },
	// With an 11-character name, the trailing space would force a blank page.
	{ "mefait.gcg", kGameTypeNone, 18, 0, " denkt an den Schmerz seiner Eltern, ", " denkt an den Schmerz seiner Eltern," },
	// Spanish palace warning at parents-movie frame 110 (item 12, alternative 0).
	// Abracadabra on DOS, Atari ST and Amiga.
	{ "mefait.gce", kGameTypeNone, 12, 0,
		"\"\255 Toda la corte nos acompa\244a,as\241 que,\255no salgas de tus aposentos !\"",
		"\"\255Toda la corte nos acompa\244a, as\241 que no salgas de tus aposentos!\"" },
	// Baba Yaga on Atari ST and Amiga.
	{ "mefait.gce", kGameTypeNone, 12, 0,
		"\"\255 Toda la corte nos acompa\244a,as\241 que,\255no salgas de tu aposentos !\"",
		"\"\255Toda la corte nos acompa\244a, as\241 que no salgas de tus aposentos!\"" },
	// Baba Yaga DOS uses unaccented "asi".
	{ "mefait.gce", kGameTypeNone, 12, 0,
		"\"\255 Toda la corte nos acompa\244a,asi que,\255no salgas de tu aposentos !\"",
		"\"\255Toda la corte nos acompa\244a, as\241 que no salgas de tus aposentos!\"" },
	{ "foretg.gca", kGameTypeNone, 4, 2, "You nicked him!", "You touched the beast!" },
	{ "foretm.gca", kGameTypeNone, 6, 0, "After all these adventures,", "After all these adventures, " },
	// Rebalance the Spanish Chapter 3 defeat and English parents-movie hint.
	// Otherwise "bosque..." or "glove!" spills onto a page of its own.
	// Each first chunk is also present in the other game's different caption.
	{ "mechant1.gce", kGameTypeAbracadabra, 10, 0, " muy agotado, debe", " muy agotado, debe descansar," },
	{ "mechant1.gce", kGameTypeAbracadabra, 10, 1,
		"descansar, para volver al principio del bosque...", "para volver al principio del bosque..." },
	{ "mefait.gca", kGameTypeBabaYaga, 20, 0, " could find it,", " could find it, he could" },
	{ "mefait.gca", kGameTypeBabaYaga, 20, 1,
		"he could go after Baba Yaga and the magic glove!", "go after Baba Yaga and the magic glove!" },
	// Baba Yaga DOS's longer Spanish warning strands the closing punctuation.
	{ "mefait.gce", kGameTypeNone, 10, 0,
		"\"\255 Cierra bien las puertas y no abras a nadie !\"", "\"\255Cierra bien las puertas y no abras a nadie!\"" },
	// Add vocative punctuation around the child-name reference without
	// replacing the name or the German spelling variants.
	{ "mechant1.gct", kGameTypeNone, 2, 0, "Attention ", "Attention, " },
	{ "mechant1.gcg", kGameTypeNone, 2, 0, "Aufgepa\341t ", "Aufgepa\341t, " },
	{ "mechant1.gcg", kGameTypeNone, 2, 0, "Aufgepasst ", "Aufgepasst, " },
	{ "mechant1.gca", kGameTypeNone, 2, 0, "Look out ", "Look out, " },
	{ "mechant1.gce", kGameTypeNone, 2, 0, "\255 Atenci\242n ", "\255Atenci\242n, " },
	{ "mechant1.gce", kGameTypeNone, 2, 0, " !", "!" },
	{ "mechant1.gci", kGameTypeNone, 2, 0, "Attenzione ", "Attenzione, " },
	{ "sorciere.gct", kGameTypeNone, 2, 0, "Attention ", "Attention, " },
	{ "sorciere.gcg", kGameTypeNone, 2, 0, "Achtung ", "Achtung, " },
	{ "sorciere.gca", kGameTypeNone, 2, 0, "Look out ", "Look out, " },
	{ "sorciere.gca", kGameTypeNone, 2, 1, "Fight back ", "Fight back, " },
	{ "sorciere.gce", kGameTypeNone, 2, 0, "\255 Atenci\242n ", "\255Atenci\242n, " },
	{ "sorciere.gce", kGameTypeNone, 2, 0, " !", "!" },
	{ "sorciere.gci", kGameTypeNone, 2, 0, "Attenzione ", "Attenzione, " },
	{ "foretm.gce", kGameTypeNone, 2, 2, "\255 Vamos ", "\255Vamos, " },
	{ "foretm.gce", kGameTypeNone, 2, 2, " !", "!" }
};

} // End of namespace OnceUpon

} // End of namespace Gob

#endif // GOB_PREGOB_ONCEUPON_TEXT_CORRECTIONS_H

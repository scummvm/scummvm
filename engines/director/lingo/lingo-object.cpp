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

#include "common/endian.h"

#include "graphics/macgui/mactext.h"

#include "director/director.h"
#include "director/cast.h"
#include "director/movie.h"
#include "director/score.h"
#include "director/picture.h"
#include "director/window.h"
#include "director/castmember/castmember.h"
#include "director/lingo/lingo-ast.h"
#include "director/lingo/lingo-audiofilter.h"
#include "director/lingo/lingo-bytearray.h"
#include "director/lingo/lingo-code.h"
#include "director/lingo/lingo-filter.h"
#include "director/lingo/lingo-matrix.h"
#include "director/lingo/lingo-the.h"
#include "director/lingo/lingo-sound.h"
#include "director/lingo/lingo-timeout.h"
#include "director/lingo/lingo-values.h"
#ifdef USE_DIRECTOR_3D
#include "director/lingo/xtras-cast/havokxtra.h"
#include "director/lingo/xtras-cast/shockwave3devents.h"
#include "director/lingo/xtras-cast/shockwave3dobject.h"
#endif
#include "director/lingo/xtras-cast/mixerxtra.h"
#include "director/lingo/xtras-cast/shockwave3dservices.h"

#include "director/lingo/xlibs/a/aiff.h"
#include "director/lingo/xlibs/a/applecdxobj.h"
#include "director/lingo/xlibs/a/askuser.h"
#include "director/lingo/xlibs/b/backdrop.h"
#include "director/lingo/xlibs/b/barakeobj.h"
#include "director/lingo/xlibs/b/batqt.h"
#include "director/lingo/xlibs/b/bimxobj.h"
#include "director/lingo/xlibs/b/blitpict.h"
#include "director/lingo/xlibs/b/blockthedrawingxobj.h"
#include "director/lingo/xlibs/c/cdromxobj.h"
#include "director/lingo/xlibs/c/closebleedwindowxcmd.h"
#include "director/lingo/xlibs/c/colorxobj.h"
#include "director/lingo/xlibs/c/colorcursorxobj.h"
#include "director/lingo/xlibs/c/commport.h"
#include "director/lingo/xlibs/c/consumer.h"
#include "director/lingo/xlibs/c/cursorxobj.h"
#include "director/lingo/xlibs/d/darkenscreen.h"
#include "director/lingo/xlibs/d/dateutil.h"
#include "director/lingo/xlibs/d/developerStack.h"
#include "director/lingo/xlibs/d/dialogsxobj.h"
#include "director/lingo/xlibs/d/dirutil.h"
#include "director/lingo/xlibs/d/dolist.h"
#include "director/lingo/xlibs/d/dllglue.h"
#include "director/lingo/xlibs/d/dpwavi.h"
#include "director/lingo/xlibs/d/dpwqtw.h"
#include "director/lingo/xlibs/d/draw.h"
#include "director/lingo/xlibs/e/ecdctrl.h"
#include "director/lingo/xlibs/e/ednox.h"
#include "director/lingo/xlibs/e/euclid.h"
#include "director/lingo/xlibs/e/eventq.h"
#include "director/lingo/xlibs/f/fadegammadownxcmd.h"
#include "director/lingo/xlibs/f/fadegammaupxcmd.h"
#include "director/lingo/xlibs/f/fadegammaxcmd.h"
#include "director/lingo/xlibs/f/fedracul.h"
#include "director/lingo/xlibs/f/feimasks.h"
#include "director/lingo/xlibs/f/feiprefs.h"
#include "director/lingo/xlibs/f/fileexists.h"
#include "director/lingo/xlibs/f/fileio.h"
#include "director/lingo/xlibs/f/findereventsxcmd.h"
#include "director/lingo/xlibs/f/findfolder.h"
#include "director/lingo/xlibs/f/findsys.h"
#include "director/lingo/xlibs/f/findwin.h"
#include "director/lingo/xlibs/f/flushxobj.h"
#include "director/lingo/xlibs/f/fplayxobj.h"
#include "director/lingo/xlibs/f/fsutil.h"
#include "director/lingo/xlibs/f/flushmousexfcn.h"
#include "director/lingo/xlibs/g/genutils.h"
#include "director/lingo/xlibs/g/getpath.h"
#include "director/lingo/xlibs/g/getpreffolderpath.h"
#include "director/lingo/xlibs/g/getscreenrectsxfcn.h"
#include "director/lingo/xlibs/g/getscreensizexfcn.h"
#include "director/lingo/xlibs/g/getsoundinlevel.h"
#include "director/lingo/xlibs/g/gpid.h"
#include "director/lingo/xlibs/g/getuinfo.h"
#include "director/lingo/xlibs/g/getsoundxfcn.h"
#include "director/lingo/xlibs/h/henry.h"
#include "director/lingo/xlibs/h/hitmap.h"
#include "director/lingo/xlibs/i/inixobj.h"
#include "director/lingo/xlibs/i/instobj.h"
#include "director/lingo/xlibs/j/jwxini.h"
#include "director/lingo/xlibs/i/iscd.h"
#include "director/lingo/xlibs/i/ispippin.h"
#include "director/lingo/xlibs/j/jitdraw3.h"
#include "director/lingo/xlibs/l/labeldrvxobj.h"
#include "director/lingo/xlibs/l/listdev.h"
#include "director/lingo/xlibs/m/maniacbg.h"
#include "director/lingo/xlibs/m/mapnavigatorxobj.h"
#include "director/lingo/xlibs/m/memcheckxobj.h"
#include "director/lingo/xlibs/m/memoryxobj.h"
#include "director/lingo/xlibs/m/misc.h"
#include "director/lingo/xlibs/m/miscx.h"
#include "director/lingo/xlibs/m/mmaskxobj.h"
#include "director/lingo/xlibs/m/mmovie.h"
#include "director/lingo/xlibs/m/moovxobj.h"
#include "director/lingo/xlibs/m/movemousejp.h"
#include "director/lingo/xlibs/m/movemousexobj.h"
#include "director/lingo/xlibs/m/movieidxxobj.h"
#include "director/lingo/xlibs/m/movutils.h"
#include "director/lingo/xlibs/m/msfile.h"
#include "director/lingo/xlibs/m/mystisle.h"
#include "director/lingo/xlibs/m/mazexobj.h"
#include "director/lingo/xlibs/m/myfolder.h"
#include "director/lingo/xlibs/o/openbleedwindowxcmd.h"
#include "director/lingo/xlibs/o/orthoplayxobj.h"
#include "director/lingo/xlibs/p/paco.h"
#include "director/lingo/xlibs/p/palxobj.h"
#include "director/lingo/xlibs/p/panel.h"
#include "director/lingo/xlibs/p/panomovie.h"
#include "director/lingo/xlibs/p/pharaohs.h"
#include "director/lingo/xlibs/p/popupmenuxobj.h"
#include "director/lingo/xlibs/p/porta.h"
#include "director/lingo/xlibs/p/prefpath.h"
#include "director/lingo/xlibs/p/printomatic.h"
#include "director/lingo/xlibs/p/processxobj.h"
#include "director/lingo/xlibs/p/putcurs.h"
#include "director/lingo/xlibs/p/playsoundmoviexobj.h"
#include "director/lingo/xlibs/q/qtcatmovieplayerxobj.h"
#include "director/lingo/xlibs/q/qtsupport.h"
#include "director/lingo/xlibs/q/qtmovie.h"
#include "director/lingo/xlibs/q/qtversionxfcn.h"
#include "director/lingo/xlibs/q/qtvr.h"
#include "director/lingo/xlibs/q/quicktime.h"
#include "director/lingo/xlibs/r/redeyesound.h"
#include "director/lingo/xlibs/r/registercomponent.h"
#include "director/lingo/xlibs/r/remixxcmd.h"
#include "director/lingo/xlibs/r/runninginforeground.h"
#include "director/lingo/xlibs/s/serialportxobj.h"
#include "director/lingo/xlibs/s/smallutil.h"
#include "director/lingo/xlibs/s/soundjam.h"
#include "director/lingo/xlibs/s/spacemgr.h"
#include "director/lingo/xlibs/s/speakervol.h"
#include "director/lingo/xlibs/s/stagetc.h"
#include "director/lingo/xlibs/s/stagetocast.h"
#include "director/lingo/xlibs/s/syscolor.h"
#include "director/lingo/xlibs/s/savenrestorexobj.h"
#include "director/lingo/xlibs/s/stagectl.h"
#include "director/lingo/xlibs/t/tengu.h"
#include "director/lingo/xlibs/t/temnotaxobj.h"
#include "director/lingo/xlibs/u/unittest.h"
#include "director/lingo/xlibs/v/valkyrie.h"
#include "director/lingo/xlibs/v/versions.h"
#include "director/lingo/xlibs/v/videodiscxobj.h"
#include "director/lingo/xlibs/v/vmisonxfcn.h"
#include "director/lingo/xlibs/v/vmpresent.h"
#include "director/lingo/xlibs/v/volumelist.h"
#include "director/lingo/xlibs/v/voyagerxsound.h"
#include "director/lingo/xlibs/w/widget.h"
#include "director/lingo/xlibs/w/window.h"
#include "director/lingo/xlibs/w/wininfo.h"
#include "director/lingo/xlibs/w/winxobj.h"
#include "director/lingo/xlibs/x/xcmdglue.h"
#include "director/lingo/xlibs/x/xio.h"
#include "director/lingo/xlibs/x/xplayanim.h"
#include "director/lingo/xlibs/x/xplaypacoxfcn.h"
#include "director/lingo/xlibs/x/xsoundxfcn.h"
#include "director/lingo/xlibs/x/xwin.h"
#include "director/lingo/xlibs/y/yasix.h"
#include "director/lingo/xtras/a/actimectrl.h"
#include "director/lingo/xtras/a/actionscriptobjects.h"
#include "director/lingo/xtras/a/activex.h"
#include "director/lingo/xtras/a/actkey.h"
#include "director/lingo/xtras/a/amplitude.h"
#include "director/lingo/xtras/a/audio.h"
#include "director/lingo/xtras/b/border.h"
#include "director/lingo/xtras/b/budapi.h"
#include "director/lingo/xtras/c/capslock.h"
#include "director/lingo/xtras/d/directos.h"
#include "director/lingo/xtras/d/directsound.h"
#include "director/lingo/xtras/d/dirmmx.h"
#include "director/lingo/xtras/d/displayres.h"
#include "director/lingo/xtras/d/datetime.h"
#include "director/lingo/xtras/d/dmfade.h"
#include "director/lingo/xtras/d/dmpack1.h"
#include "director/lingo/xtras/d/dmpack2.h"
#include "director/lingo/xtras/d/dmstars.h"
#include "director/lingo/xtras/d/dmwaves.h"
#include "director/lingo/xtras/d/dmxtremepack.h"
#include "director/lingo/xtras/d/draccess.h"
#include "director/lingo/xtras/d/driveletter.h"
#include "director/lingo/xtras/f/fileflex.h"
#include "director/lingo/xtras/f/fileio.h"
#include "director/lingo/xtras/f/fileutil.h"
#include "director/lingo/xtras/f/filextra.h"
#include "director/lingo/xtras/f/filextra4.h"
#include "director/lingo/xtras/f/freeregedit.h"
#include "director/lingo/xtras/f/funcolorbucket.h"
#include "director/lingo/xtras/g/getdir.h"
#include "director/lingo/xtras/g/glu32.h"
#include "director/lingo/xtras/h/havasfile.h"
#include "director/lingo/xtras/j/joystick.h"
#include "director/lingo/xtras/k/keypoll.h"
#include "director/lingo/xtras/l/leechprotectionremovalhelp.h"
#include "director/lingo/xtras/m/masterapp.h"
#include "director/lingo/xtras/m/mbox.h"
#include "director/lingo/xtras/m/mui.h"
#include "director/lingo/xtras/m/multiuser.h"
#include "director/lingo/xtras/n/netlingo.h"
#include "director/lingo/xtras/o/openurl.h"
#include "director/lingo/xtras/o/oscheck.h"
#include "director/lingo/xtras/o/osutil.h"
#include "director/lingo/xtras/p/paintx.h"
#include "director/lingo/xtras/p/propsave.h"
#include "director/lingo/xtras/q/qtvrxtra.h"
#include "director/lingo/xtras/r/realmediasupport.h"
#include "director/lingo/xtras/r/registryreader.h"
#include "director/lingo/xtras/r/resolution.h"
#include "director/lingo/xtras/r/resx.h"
#include "director/lingo/xtras/r/rtk.h"
#include "director/lingo/xtras/s/scrnutil.h"
#include "director/lingo/xtras/s/scrnxtra.h"
#include "director/lingo/xtras/s/smacker.h"
#include "director/lingo/xtras/s/speechxtra.h"
#include "director/lingo/xtras/s/staytoonedhall.h"
#include "director/lingo/xtras/s/staytoonedball.h"
#include "director/lingo/xtras/s/staytoonedglop.h"
#include "director/lingo/xtras/s/staytoonedhigh.h"
#include "director/lingo/xtras/s/staytoonedober.h"
#include "director/lingo/xtras/s/staytoonedtoon.h"
#include "director/lingo/xtras/s/setmouse.h"
#include "director/lingo/xtras/t/textcruncher.h"
#include "director/lingo/xtras/t/timextra.h"
#include "director/lingo/xtras/u/unzipxtra.h"
#include "director/lingo/xtras/v/v12dbe.h"
#include "director/lingo/xtras/v/vlist.h"
#include "director/lingo/xtras/x/xmlparser.h"
#include "director/lingo/xtras/x/xsound.h"
#include "director/lingo/xtras/z/zipxtra.h"

namespace Director {

static const struct PredefinedProto {
	const char *name;
	void (*func)(int);
	int minArgs;	// -1 -- arglist
	int maxArgs;
	int type;
	int version;
} predefinedMethods[] = {
	// all except window
	{ "new",					LM::m_new,					-1, 0,	kAllObj,				200 },	// D2

	// factory and XObject
	{ "describe",				LM::m_describe,				 0, 0,	kXObj,					200 },	// D2
	{ "dispose",				LM::m_dispose,				 0, 0,	kFactoryObj | kXObj,	200 },	// D2
	{ "get",					LM::m_get,					 1, 1,	kFactoryObj,			200 },	// D2
	{ "instanceRespondsTo",		LM::m_instanceRespondsTo,	 1, 1,	kXObj,					300 },	// D3
	{ "messageList",			LM::m_messageList,			 0, 0,	kXObj,					300 },	// D3
	{ "name",					LM::m_name,					 0, 0,	kXObj,					300 },	// D3
	{ "perform",				LM::m_perform,				-1, 0,	kFactoryObj | kXObj,	200 },	// D2
	{ "put",					LM::m_put,					 2, 2,	kFactoryObj,			200 },	// D2
	{ "respondsTo",				LM::m_respondsTo,			 1, 1,	kXObj,					200 },	// D2

	// script object
	{ "handler",				LM::m_handler,				 1, 1,	kScriptObj,				700 },	// D7
	{ "handlers",				LM::m_handlers,				 0, 0,	kScriptObj,				700 },	// D7
	{ "rawNew",					LM::m_rawNew,				-1, 0,	kScriptObj,				800 },	// D8

	// script object and Xtra
	{ "birth",					LM::m_new,					-1, 0,	kScriptObj | kXtraObj,	400 },	// D4

	{ nullptr, nullptr, 0, 0, 0, 0 }
};

static const MethodProto windowMethods[] = {
	// window / stage
	{ "close",					LM::m_close,				 0, 0,	400 },			// D4
	{ "forget",					LM::m_forget,				 0, 0,	400 },			// D4
	{ "open",					LM::m_open,					 0, 0,	400 },			// D4
	{ "moveToBack",				LM::m_moveToBack,			 0, 0,	400 },			// D4
	{ "moveToFront",			LM::m_moveToFront,			 0, 0,	400 },			// D4
	{ "maximize",				LM::m_maximize,				 0, 0,	1000 },			// D10
	{ "mergeProps",				LM::m_mergeProps,			-1, 0,	1000 },			// D10
	{ "minimize",				LM::m_minimize,				 0, 0,	1000 },			// D10
	{ "restore",				LM::m_restore,				 0, 0,	1000 },			// D10
	{ nullptr, nullptr, 0, 0, 0 }
};

static void m_makeScriptedSprite(int nargs) {
	Datum sprite(static_cast<ChannelObject *>(g_lingo->_state->me.u.obj)->_channelId), puppet(1);
	sprite.type = SPRITEREF;
	Datum location = nargs > 1 ? g_lingo->pop() : Datum();
	Datum member = nargs > 0 ? g_lingo->pop() : Datum();
	if ((nargs > 0 && member.type != CASTREF) || (nargs > 1 && location.type != POINT)) {
		g_lingo->lingoError("%s expected", member.type != CASTREF ? "Cast member" : "Point");
		return;
	}

	g_lingo->setTheSprite(sprite, kThePuppet, puppet);

	if (nargs > 0) {
		CastMember *cast = g_director->getCurrentMovie()->getCastMember(*member.u.cast);
		const Common::Rect &stage = g_director->getStage()->getMacWindow()->getInnerDimensions();
		g_lingo->setTheSprite(sprite, kTheMember, member);

		if (cast && (nargs < 2 || cast->_type == kCastShape)) {
			// In the middle of the stage
			Common::Rect bbox = cast->getInitialRect();
			bbox.moveTo((stage.width() - bbox.width()) / 2, (stage.height() - bbox.height()) / 2);
			Datum rect(bbox);
			g_lingo->setTheSprite(sprite, kTheRect, rect);
		} else if (nargs < 2) {
			location = Datum(Common::Point(stage.width() / 2, stage.height() / 2));
		}

		if (location.type == POINT)
			g_lingo->setTheSprite(sprite, kTheLoc, location);
	}

	g_lingo->push(sprite);
}

static void m_removeScriptedSprite(int nargs) {
	Datum sprite(static_cast<ChannelObject *>(g_lingo->_state->me.u.obj)->_channelId), puppet(0);
	g_lingo->setTheSprite(sprite, kThePuppet, puppet);
	g_lingo->push(Datum(0));
}

static const MethodProto channelMethods[] = {
	{ "makeScriptedSprite",		m_makeScriptedSprite,	0, 2, 1000 },
	{ "removeScriptedSprite",	m_removeScriptedSprite,	0, 0, 1000 },
	{ nullptr, nullptr, 0, 0, 0 }
};

void Lingo::initMethods() {
	for (const PredefinedProto *mtd = predefinedMethods; mtd->name; mtd++) {
		if (mtd->version > _vm->getVersion())
			continue;

		Symbol sym;
		sym.name = new Common::String(mtd->name);
		sym.type = HBLTIN;
		sym.nargs = mtd->minArgs;
		sym.maxArgs = mtd->maxArgs;
		sym.targetType = mtd->type;
		sym.u.bltin = mtd->func;
		_methods[mtd->name] = sym;
	}
	Window::initMethods(windowMethods);
	LingoValues::initMethods();
	LingoMatrix::initMethods();
	LingoByteArray::initMethods();
	LingoFilter::initMethods();
	LingoSound::initMethods();
	LingoAudioFilter::initMethods();
	MixerXtra::initMethods();
	LingoTimeout::initMethods();
	ChannelObject::initMethods(channelMethods);
	WindowOptions::initMethods();
	RendererServicesObject::initMethods();
#ifdef USE_DIRECTOR_3D
	Shockwave3DObject::initMethods();
	W3DEvents::initMethods();
#endif
}

void Lingo::cleanupMethods() {
	_methods.clear();
	Window::cleanupMethods();
	LingoValues::cleanupMethods();
	LingoMatrix::cleanupMethods();
	LingoByteArray::cleanupMethods();
	LingoFilter::cleanupMethods();
	LingoSound::cleanupMethods();
	LingoAudioFilter::cleanupMethods();
	MixerXtra::cleanupMethods();
	LingoTimeout::cleanupMethods();
	ChannelObject::cleanupMethods();
	WindowOptions::cleanupMethods();
	RendererServicesObject::cleanupMethods();
#ifdef USE_DIRECTOR_3D
	Shockwave3DObject::cleanupMethods();
	W3DEvents::cleanupMethods();
#endif
}

#define XLIBDEF(class, flags, version) \
	{ #class, class::fileNames, class::open, class::close, flags, version }

static const struct XLibProto {
	const char *className;
	const XlibFileDesc *names;
	XLibOpenerFunc opener;
	XLibCloserFunc closer;
	int type;
	int version;
} xlibs[] = {
	XLIBDEF(ActImeCtrlXtra,		kXtraObj,					500),	// D5
	XLIBDEF(ActKeyXtra,			kXtraObj,					500),	// D5
	XLIBDEF(ActionScriptObjectsXtra,	kXtraObj,	900),	// D9
	XLIBDEF(ActiveXXtra,			kXtraObj,					600),	// D6
	XLIBDEF(AiffXObj,			kXObj,			400),	// D4
	XLIBDEF(AmplitudeXtra,			kXtraObj,					500),	// D5
	XLIBDEF(AppleCDXObj,		kXObj,			300),	// D3
	XLIBDEF(AskUser,			kXObj,			400),	// D4
	XLIBDEF(AudioXtra,			kXtraObj,					500),	// D5
	XLIBDEF(BackdropXObj,		kXObj,			400),	// D4
	XLIBDEF(BarakeObj,			kXObj,			400),	// D4
	XLIBDEF(BatQT,				kXObj,			400),	// D4
	XLIBDEF(BIMXObj,			kXObj,			400),	// D4
	XLIBDEF(BlitPictXObj,		kXObj,			400),	// D4
	XLIBDEF(BlockTheDrawingXObj,			kXObj,					400),	// D4
	XLIBDEF(BorderXtra,			kXtraObj,		500),	// D5
	XLIBDEF(BudAPIXtra,			kXtraObj,					500),	// D5
	XLIBDEF(CDROMXObj,			kXObj,			200),	// D2
	XLIBDEF(CapsLockXtra,			kXtraObj,					500),	// D5
	XLIBDEF(CloseBleedWindowXCMD,kXObj,			300),	// D3
	XLIBDEF(ColorXObj,			kXObj,			400),	// D4
	XLIBDEF(ColorCursorXObj,	kXObj,			400),	// D4
	XLIBDEF(CommPortXObj,			kXObj,					300),	// D3
	XLIBDEF(ConsumerXObj,		kXObj,			400),	// D4
	XLIBDEF(CursorXObj,			kXObj,			400),	// D4
	XLIBDEF(DLLGlueXObj,		kXObj,			400),	// D4
	XLIBDEF(DPWAVIXObj,			kXObj,			300),	// D3
	XLIBDEF(DPWQTWXObj,			kXObj,			300),	// D3
	XLIBDEF(DarkenScreen,		kXObj,			300),	// D3
	XLIBDEF(DateTimeXtra,			kXtraObj,					500),	// D5
	XLIBDEF(DateUtilXObj,		kXObj,			400),	// D4
	XLIBDEF(DeveloperStack,		kXObj,			300),	// D3
	XLIBDEF(DialogsXObj,		kXObj,			400),	// D4
	XLIBDEF(DirMMXXtra,			kXtraObj,					600),	// D6
	XLIBDEF(DirUtilXObj,		kXObj,			400),	// D4
	XLIBDEF(DmFadeXtra,		kXtraObj,		500),	// D5
	XLIBDEF(DmPack1Xtra,		kXtraObj,		500),	// D5
	XLIBDEF(DmPack2Xtra,		kXtraObj,		500),	// D5
	XLIBDEF(DmStarsXtra,		kXtraObj,		500),	// D5
	XLIBDEF(DmWavesXtra,		kXtraObj,		500),	// D5
	XLIBDEF(DmXtremePackXtra,	kXtraObj,		500),	// D5
	XLIBDEF(DoListXCMD,			kXObj,			200),	// D2
	XLIBDEF(DirectOSXtra,			kXtraObj,					500),	// D5
	XLIBDEF(DirectsoundXtra,	kXtraObj,		500),	// D5
	XLIBDEF(DisplayResXtra,			kXtraObj,					500),	// D5
	XLIBDEF(DrAccessXtra,			kXtraObj,					500),	// D5
	XLIBDEF(DrawXObj,			kXObj,			400),	// D4
	XLIBDEF(DriveLetterXtra,			kXtraObj,					500),	// D5
	XLIBDEF(ECDCtrlXObj,			kXObj,					400),	// D4
	XLIBDEF(Ednox,				kXObj,			300),	// D3
	XLIBDEF(EuclidXObj,			kXObj,					400),	// D4
	XLIBDEF(EventQXObj,			kXObj,			400),	// D4
	XLIBDEF(FEDraculXObj,		kXObj,			400),	// D4
	XLIBDEF(FEIMasksXObj,		kXObj,			400),	// D4
	XLIBDEF(FEIPrefsXObj,		kXObj,			400),	// D4
	XLIBDEF(FSUtilXObj,			kXObj,			400),	// D4
	XLIBDEF(FadeGammaDownXCMD,	kXObj,			400),	// D4
	XLIBDEF(FadeGammaUpXCMD,	kXObj,			400),	// D4
	XLIBDEF(FadeGammaXCMD,		kXObj,			400),	// D4
	XLIBDEF(FileExists,			kXObj,			300),	// D3
	XLIBDEF(FileFlexXtra,			kXtraObj,					500),	// D5
	XLIBDEF(FileIO,				kXObj | kXtraObj,200),	// D2
	XLIBDEF(FileUtilXtra,			kXtraObj,					500),	// D5
	XLIBDEF(FileXtra,			kXtraObj,		500),	// D5
	XLIBDEF(FileXtra4Xtra,			kXtraObj,					500),	// D5
	XLIBDEF(FindFolder,			kXObj,			300),	// D3
	XLIBDEF(FindSys,			kXObj,			400),	// D4
	XLIBDEF(FindWin,			kXObj,			400),	// D4
	XLIBDEF(FinderEventsXCMD,	kXObj,			400),	// D4
	XLIBDEF(FlushMouseXFCN,			kXObj,					300),	// D3
	XLIBDEF(FlushXObj,			kXObj,			300),	// D3
	XLIBDEF(FPlayXObj,			kXObj,			200),	// D2
	XLIBDEF(FreeRegEditXtra,			kXtraObj,					500),	// D5
	XLIBDEF(FunColorBucketXtra,			kXtraObj,					500),	// D5
	XLIBDEF(GLU32Xtra,			kXtraObj,					500),	// D5
	XLIBDEF(GenUtilsXObj,		kXObj,			400),	// D4
	XLIBDEF(GetDirXtra,			kXtraObj,					500),	// D5
	XLIBDEF(GetPathXObj,			kXObj,					400),	// D4
	XLIBDEF(GetPrefFolderPath,	kXObj,			300),	// D3
	XLIBDEF(GetScreenRectsXFCN,	kXObj,			300),	// D3
	XLIBDEF(GetScreenSizeXFCN,	kXObj,			300),	// D3
	XLIBDEF(GetSoundInLevelXObj,kXObj,			400),	// D4
	XLIBDEF(GetSoundXFCN,			kXObj,					300),	// D3
	XLIBDEF(GetUInfoXObj,			kXObj,					400),	// D4
	XLIBDEF(GpidXObj,			kXObj,			400),	// D4
	XLIBDEF(HavasFileXtra,				kXtraObj,					500),	// D5
	XLIBDEF(OSUtilXtra,			kXtraObj,					500),	// D5
	XLIBDEF(PropSaveXtra,			kXtraObj,					500),	// D5
	XLIBDEF(RedEyeSoundXObj,			kXObj,					400),	// D4
	XLIBDEF(ResolutionXtra,			kXtraObj,					700),	// D7
	XLIBDEF(ScrnXtraXtra,			kXtraObj,					500),	// D5
	XLIBDEF(SpeakerVolXObj,			kXObj,					300),	// D3
	XLIBDEF(TextCruncherXtra,			kXtraObj,					500),	// D5
	XLIBDEF(ZipXtraXtra,			kXtraObj,					800),	// D8
#ifdef USE_DIRECTOR_3D
	XLIBDEF(HavokXtra,			kXtraObj,					850),	// D8.5
#endif
	XLIBDEF(HenryXObj,			kXObj,			400),	// D4
	XLIBDEF(HitMapXObj,			kXObj,			400),	// D4
	XLIBDEF(IniXObj,			kXObj,			400),	// D4
	XLIBDEF(InstObjXObj,		kXObj,			400),	// D4
	XLIBDEF(IsCD,				kXObj,			300),	// D3
	XLIBDEF(IsPippin,			kXObj,			400),	// D4
	XLIBDEF(JITDraw3XObj,		kXObj,			400),	// D4
	XLIBDEF(JourneyWareXINIXObj,kXObj,			400),	// D4
	XLIBDEF(JoystickXtra,			kXtraObj,					500),	// D5
	XLIBDEF(KeypollXtra,		kXtraObj,		500),	// D5
	XLIBDEF(LabelDrvXObj,		kXObj,			400),	// D4
	XLIBDEF(LeechProtectionRemovalHelpXtra,			kXtraObj,					850),	// D8
	XLIBDEF(ListDevXObj,		kXObj,			500),	// D5
	XLIBDEF(MBoxXtra,			kXtraObj,					500),	// D5
	XLIBDEF(MMovieXObj,			kXObj,			400),	// D4
	XLIBDEF(ManiacBgXObj,		kXObj,			300),	// D3
	XLIBDEF(MapNavigatorXObj,	kXObj,			400),	// D4
	XLIBDEF(MasterAppXtra,		kXtraObj,		500),	// D5
	XLIBDEF(MazeXObj,			kXObj,					400),	// D4
	XLIBDEF(MemCheckXObj,		kXObj,			400),	// D4
	XLIBDEF(MemoryXObj,			kXObj,			300),	// D3
	XLIBDEF(Misc,				kXObj,			400),	// D4
	XLIBDEF(MiscX,				kXObj,			400),	// D4
	XLIBDEF(MMaskXObj,			kXObj,			400),	// D4
	XLIBDEF(MoovXObj,			kXObj,			300),	// D3
	XLIBDEF(MoveMouseJPXObj,	kXObj,			400),	// D4
	XLIBDEF(MoveMouseXObj,		kXObj,			400),	// D4
	XLIBDEF(MovieIdxXObj,		kXObj,			400),	// D4
	XLIBDEF(MovUtilsXObj,		kXObj,			400),	// D4
	XLIBDEF(MSFile,             kXObj,          400),   // D4
	XLIBDEF(MuiXtra,			kXtraObj,					500),	// D5
	XLIBDEF(MultiuserXtra,			kXtraObj,					600),	// D6
	XLIBDEF(MyFolderXObj,			kXObj,					400),	// D4
	XLIBDEF(MystIsleXObj,		kXObj,			400),	// D4
	XLIBDEF(NavMovie,			kXObj,			300),	// D3
	XLIBDEF(NetLingoXtra,			kXtraObj,					500),	// D5
	XLIBDEF(OSCheckXtra,		kXtraObj,		400),	// D4
	XLIBDEF(OpenBleedWindowXCMD,kXObj,			300),	// D3
	XLIBDEF(OpenURLXtra,		kXtraObj,		500),	// D5
	XLIBDEF(OrthoPlayXObj,		kXObj,			400),	// D4
	XLIBDEF(PACoXObj,			kXObj,			300),	// D3
	XLIBDEF(PaintXXtra,			kXtraObj,					500),	// D5
	XLIBDEF(PalXObj,			kXObj,			400),	// D4
	XLIBDEF(PanelXObj,			kXObj,			200),	// D2
	XLIBDEF(PanoMovie,			kXObj,			300),	// D3
	XLIBDEF(PharaohsXObj,		kXObj,			400),	// D4
	XLIBDEF(PlaySoundMovieXObj,			kXObj,					400),	// D4
	XLIBDEF(PopUpMenuXObj,		kXObj,			200),	// D2
	XLIBDEF(Porta,				kXObj,			300),	// D3
	XLIBDEF(PrefPath,			kXObj,			400),	// D4
	XLIBDEF(PrintOMaticXObj,	kXObj | kXtraObj,400),	// D4
	XLIBDEF(ProcessXObj,		kXObj,			400),	// D4
	XLIBDEF(PutcursXObj,		kXObj,			400),	// D4
	XLIBDEF(QTCatMoviePlayerXObj,kXObj,			400),	// D4
	XLIBDEF(QTMovie,			kXObj,			400),	// D4
	XLIBDEF(QTSupport,			kXtraObj,		600),	// D6
	XLIBDEF(QTVR,				kXObj,			400),	// D4
	XLIBDEF(QTVersionXFCN,			kXObj,					300),	// D3
	XLIBDEF(QtvrxtraXtra,		kXtraObj,		500),	// D5
	XLIBDEF(Quicktime,			kXObj,			300),	// D3
	XLIBDEF(RealMediaSupportXtra,			kXtraObj,					850),	// D8.5
	XLIBDEF(RearWindowXObj,		kXObj,			300),	// D3
	XLIBDEF(RegisterComponent,	kXObj,			400),	// D4
	XLIBDEF(RegistryReaderXtra,			kXtraObj,					500),	// D5
	XLIBDEF(RemixXCMD,			kXObj,			300),	// D3
	XLIBDEF(RunningInForeground,	kXObj,			300),	// D3
	XLIBDEF(ResXXtra,			kXtraObj,					700),	// D7
	XLIBDEF(RolloverToolkitXtra,kXtraObj,		500),	// D5
	XLIBDEF(SaveNRestoreXObj,			kXObj,					400),	// D4
	XLIBDEF(ScrnUtilXtra,		kXtraObj,		500),	// D5
	XLIBDEF(SerialPortXObj,		kXObj,			200),	// D2
	XLIBDEF(SetMouseXtra,			kXtraObj,					500),	// D5
	XLIBDEF(SmackerXtra,			kXtraObj,					500),	// D5
	XLIBDEF(SmallUtilXObj,		kXObj,			400),	// D4
	XLIBDEF(SoundJam,			kXObj,			400),	// D4
	XLIBDEF(SpaceMgr,			kXObj,			400),	// D4
	XLIBDEF(SpeechXtraXtra,			kXtraObj,					1000),	// D10
	XLIBDEF(StageControlXObj,			kXObj,					300),	// D3
	XLIBDEF(StageTCXObj,		kXObj,			400),	// D4
	XLIBDEF(StageToCastXObj,			kXObj,					300),	// D3
	XLIBDEF(StayToonedBallXtra,			kXtraObj,					500),	// D5
	XLIBDEF(StayToonedGlopXtra,			kXtraObj,					500),	// D5
	XLIBDEF(StayToonedHallXtra,			kXtraObj,					500),	// D5
	XLIBDEF(StayToonedHighXtra,			kXtraObj,					500),	// D5
	XLIBDEF(StayToonedOberXtra,			kXtraObj,					500),	// D5
	XLIBDEF(StayToonedToonXtra,			kXtraObj,					500),	// D5
	XLIBDEF(SysColorXObj,		kXObj,			400),	// D4
	XLIBDEF(TemnotaXObj,			kXObj,					400),	// D4
	XLIBDEF(TenguXObj,			kXObj,			400),	// D4
	XLIBDEF(TimextraXtra,		kXtraObj,		500),	// D5
	XLIBDEF(UnitTestXObj,		kXObj,			400),	// D4
	XLIBDEF(UnzipXtraXtra,			kXtraObj,					1000),	// D10
	XLIBDEF(V12DbeXtra,					kXtraObj,					500),	// D5
	XLIBDEF(VListXtra,			kXtraObj,					700),	// D7
	XLIBDEF(VMPresentXObj,		kXObj,			400),	// D4
	XLIBDEF(VMisOnXFCN,			kXObj,			400),	// D4
	XLIBDEF(ValkyrieXObj,		kXObj,			400),	// D4
	XLIBDEF(VersionsXObj,		kXObj,			400),	// D4
	XLIBDEF(VideodiscXObj,		kXObj,			200),	// D2
	XLIBDEF(VolumeList,			kXObj,			300),	// D3
	XLIBDEF(VoyagerXSoundXObj,	kXObj,			400),	// D4
	XLIBDEF(WidgetXObj,			kXObj,					300),	// D3
	XLIBDEF(WinInfoXObj,		kXObj,			400),	// D4
	XLIBDEF(WindowXObj,			kXObj,			200),	// D2
	XLIBDEF(XCMDGlueXObj,		kXObj,			200),	// D2
	XLIBDEF(XPlayPACoXFCN,		kXObj,			300),	// D3
	XLIBDEF(XSoundXFCN,			kXObj,			400),	// D4
	XLIBDEF(XWINXObj,			kXObj,			300),	// D3
	XLIBDEF(XioXObj,			kXObj,			400),	// D3
	XLIBDEF(XPlayAnim,			kXObj,			300),	// D3
	XLIBDEF(XmlParserXtra,			kXtraObj,					700),	// D7
	XLIBDEF(XsoundXtra,			kXtraObj,		500),	// D5
	XLIBDEF(Yasix,				kXObj,			300),	// D3
	{ nullptr, nullptr, nullptr, nullptr, 0, 0 }
};

void Lingo::initXLibs() {
	Common::HashMap<Common::String, uint32, Common::IgnoreCase_Hash, Common::IgnoreCase_EqualTo> quirks;
	for (const XLibProto *lib = xlibs; lib->names; lib++) {
		if (lib->version > _vm->getVersion())
			continue;

		for (uint i = 0; lib->names[i].name; i++) {
			bool isQuirk = false;
			if (lib->names[i].gameId) {
				isQuirk = strcmp(lib->names[i].gameId, g_director->getGameId()) == 0;
				// If this entry belongs to a specific game, skip it unless matched
				if (!isQuirk)
					continue;
			}

			if (isQuirk) {
				quirks[lib->names[i].name] = i;
			} else if (quirks.contains(lib->names[i].name)) {
				// Ignore new entries that conflict with per-game quirks
				continue;
			}

			if (!isQuirk && _xlibOpeners.contains(lib->names[i].name))
				warning("Lingo::initXLibs(): Duplicate entry for %s", lib->names[i].name);

			debugC(5, kDebugLingoExec, "Lingo::initXLibs(): %s -> %s", lib->names[i].name, lib->className);

			_xlibOpeners[lib->names[i].name] = lib->opener;
			_xlibClosers[lib->names[i].name] = lib->closer;
			_xlibTypes[lib->names[i].name] = lib->type;
		}
	}
}

void Lingo::cleanupXLibs() {
	_xlibOpeners.clear();
	_xlibClosers.clear();
}

Common::String Lingo::normalizeXLibName(Common::String name) {
	// Normalize to remove machintosh path delimiters (':', '@:')
	name = convertPath(name);

	size_t pos = name.findLastOf(g_director->_dirSeparator);
	if (pos != Common::String::npos)
		name = name.substr(pos + 1, name.size());

	Common::Platform platform = _vm->getPlatform();
	if (platform == Common::kPlatformMacintosh || platform == Common::kPlatformMacintoshII) {
		if (name.hasSuffixIgnoreCase(".xlib"))
			name = name.substr(0, name.size() - 5);

		// The processors of an Xtra
		if (name.hasSuffixIgnoreCase(".fat") || name.hasSuffixIgnoreCase(".ppc") || name.hasSuffixIgnoreCase(".68k") || name.hasSuffixIgnoreCase(".mac"))
			name = name.substr(0, name.size() - 4);
	} else if (platform == Common::kPlatformWindows) {
		if (name.hasSuffixIgnoreCase(".dll"))
			name = name.substr(0, name.size() - 4);
		if (name.hasSuffixIgnoreCase(".x16"))
			name = name.substr(0, name.size() - 4);
		if (name.hasSuffixIgnoreCase(".x32"))
			name = name.substr(0, name.size() - 4);
	}

	name.trim();

	return name;
}

// Work which Xtras do between two frames, like the arrival of files
void Lingo::callIdle(AbstractObject *object) {
	Window *window = g_director->getCurrentWindow();
	for (auto &it : _idleCalls)
		if (it.object.u.obj == object && it.window == window)
			return;
	IdleCall call = { object, window };
	_idleCalls.push_back(call);
}

void Lingo::processIdleObjects() {
	// Each window handles what its movie has started, and the stage also what is left of closed windows
	Window *window = g_director->getCurrentWindow();
	Common::Array<Datum> objects;
	for (uint i = 0; i < _idleCalls.size();) {
		if (_idleCalls[i].window == window || !g_director->isWindowRegistered(_idleCalls[i].window)) {
			objects.push_back(_idleCalls[i].object);
			_idleCalls.remove_at(i);
		} else {
			i++;
		}
	}

	for (auto &it : objects)
		it.u.obj->idle();
}

void Lingo::openXLib(Common::String name, ObjectType type, const Common::Path &path) {
	name = normalizeXLibName(name);

	if (_openXLibs.contains(name))
		return;

	if (type == 0 && _xlibTypes.contains(name)) {
		type = (_xlibTypes[name] & kXtraObj) ? kXtraObj : kXObj;
	}

	// manual override for game quirks
	if (name.equalsIgnoreCase("fileio")) {
		if (g_director->_fileIOType == kXtraObj && g_director->getVersion() >= 500) {
			type = kXtraObj;
		} else if (g_director->_fileIOType == kXObj) {
			type = kXObj;
		}
	}

	_openXLibs[name] = type;

	if (_xlibOpeners.contains(name)) {
		(*_xlibOpeners[name])(type, path);
	} else {
		warning("Lingo::openXLib: Unimplemented xlib: '%s'", name.c_str());
		// in strict mode, break if the library is missing
		if (debugChannelSet(-1, kDebugLingoStrict)) {
			error("Lingo::openXLib: Unimplemented xlib: '%s'", name.c_str());
		}
	}
}

void Lingo::closeXLib(Common::String name) {
	name = normalizeXLibName(name);

	if (!_openXLibs.contains(name)) {
		warning("Lingo::closeXLib: xlib %s is not open", name.c_str());
		return;
	}

	ObjectType type = _openXLibs[name];
	_openXLibs.erase(name);

	if (_xlibClosers.contains(name)) {
		(*_xlibClosers[name])(type);
	} else {
		warning("Lingo::closeXLib: Unimplemented xlib: '%s'", name.c_str());
	}
}

// Projectors can contain the Xtras which come with Director, there is no file of them then
bool Lingo::openXtraWithHandler(const Common::String &handler) {
	static const struct {
		const char *name;
		const BuiltinProto *builtins;
	} xtras[] = {
		{ FileIOXtra::xlibName,				FileIOXtra::builtins },
		{ MuiXtra::xlibName,				MuiXtra::builtins },
		{ NetLingoXtra::xlibName,			NetLingoXtra::builtins },
		{ QTSupport::xlibName,				QTSupport::builtins },
		{ RealMediaSupportXtra::xlibName,	RealMediaSupportXtra::builtins },
		{ SpeechXtraXtra::xlibName,			SpeechXtraXtra::builtins },
		{ ActiveXXtra::xlibName,			ActiveXXtra::builtins },
		{ ActionScriptObjectsXtra::xlibName,	ActionScriptObjectsXtra::builtins }
	};

	for (uint i = 0; i < ARRAYSIZE(xtras); i++) {
		for (const BuiltinProto *b = xtras[i].builtins; b->name; b++) {
			if (!handler.equalsIgnoreCase(b->name) || b->version > _vm->getVersion() || _openXLibs.contains(normalizeXLibName(xtras[i].name)))
				continue;

			openXLib(xtras[i].name, kXtraObj, Common::Path());
			return true;
		}
	}

	return false;
}

void Lingo::closeOpenXLibs() {
	for (auto &it : _openXLibs) {
		// does not affect Xtras
		if (it._value == kXObj) {
			closeXLib(it._key);
		}
	}
}

void Lingo::reloadOpenXLibs() {
	OpenXLibsHash openXLibsCopy = _openXLibs;
	for (auto &it : openXLibsCopy) {
		closeXLib(it._key);
		// FIXME: keep track of where the xlib path is
		openXLib(it._key, it._value, Common::Path());
	}
}

// Initialization/disposal

void LM::m_new(int nargs) {
	// This is usually overridden by a user-defined mNew
	//
	// However, in behaviors it is often absent, and it is
	// in essence our default constructor.
	g_lingo->push(g_lingo->_state->me);
}

void LM::m_dispose(int nargs) {
	g_lingo->_state->me.u.obj->dispose();
}

/* ScriptContext */

ScriptContext::ScriptContext(Common::String name, ScriptType type, int id, uint16 castLibHint, uint16 parentNumber, int scriptId)
	: Object<ScriptContext>(name), _scriptType(type), _id(id), _castLibHint(castLibHint), _parentNumber(parentNumber), _scriptId(scriptId) {
	_objType = kScriptObj;
}

ScriptContext::ScriptContext(const ScriptContext &sc) : Object<ScriptContext>(sc) {
	_scriptType = sc._scriptType;
	_functionNames = sc._functionNames;
	_definedNames = sc._definedNames;

	for (auto &it : sc._functionHandlers) {
		_functionHandlers[it._key] = it._value;
		_functionHandlers[it._key].ctx = this;
	}
	for (auto &it : sc._eventHandlers) {
		_eventHandlers[it._key] = it._value;
		_eventHandlers[it._key].ctx = this;
	}
	_constants = sc._constants;
	_properties = sc._properties;
	_propertyNames = sc._propertyNames;

	// The values of the script itself and properties added to it stay there
	if (_objType == kScriptObj) {
		for (uint i = 0; i < sc._numAddedProps; i++) {
			_properties.erase(_propertyNames.back());
			_propertyNames.pop_back();
		}

		for (auto &it : _properties)
			it._value = Datum();
	}

	_parentNumber = sc._parentNumber;
	_scriptId = sc._scriptId;

	_id = sc._id;
	_castLibHint = sc._castLibHint;
	setCast(sc._cast);
}

ScriptContext *ScriptContext::copyScript(Cast *cast, int id) const {
	ScriptContext *result = new ScriptContext(*this);
	result->_inheritanceLevel = _inheritanceLevel;
	if (_name == Common::String::format("%d", _id))
		result->_name = Common::String::format("%d", id);
	result->_id = id;
	result->_castLibHint = cast->_castLibID;
	result->setCast(cast);
	return result;
}

ScriptContext::~ScriptContext() {
	if (_cast) {
		_cast->unregisterScriptContext(this);
	}
}

void ScriptContext::setCast(Cast *cast) {
	if (_cast == cast) {
		return;
	}
	if (_cast) {
		_cast->unregisterScriptContext(this);
	}
	_cast = cast;
	if (_cast) {
		_cast->registerScriptContext(this);
	}
}

Common::String ScriptContext::asString() {
	if (_objType == kScriptObj && _cast) {
		const CastMemberInfo *info = _cast->getCastMemberInfo(_id);
		const Common::String name = info ? info->name : _name;
		if (_inheritanceLevel > 1)
			return Common::String::format("<offspring \"%s\" %d %x>", name.c_str(), *_refCount, (uint32)(size_t)this);

		return Common::String::format("(script \"%s\")", name.c_str());
	}

	return Common::String::format("script: %d \"%s\" %d %p", _id, _name.c_str(), _inheritanceLevel, (void *)this);
}

Symbol ScriptContext::define(const Common::String &name, ScriptData *code, Common::Array<Common::String> *argNames, Common::Array<Common::String> *varNames, Common::Array<Common::String> *globalNames) {
	Symbol sym;
	sym.name = new Common::String(name);
	sym.type = HANDLER;
	sym.u.defn = code;
	sym.nargs = argNames->size();
	sym.maxArgs = argNames->size();
	sym.argNames = argNames;
	sym.varNames = varNames;
	sym.globalNames = globalNames;
	sym.ctx = this;

	if (debugChannelSet(1, kDebugCompile)) {
		debugC(1, kDebugCompile, "%s", g_lingo->formatFunctionBody(sym).c_str());
		debugC(1, kDebugCompile, "<end define code>");
	}

	if (!_functionHandlers.contains(name))
		_definedNames.push_back(name);
	_functionHandlers[name] = sym;
	if (g_lingo->_eventHandlerTypeIds.contains(name)) {
		_eventHandlers[g_lingo->_eventHandlerTypeIds[name]] = sym;
	}

	return sym;
}

// D6+ calls the statements outside of the handlers of a score script like handlers of these events
void ScriptContext::defineGenericHandlers() {
	if (!_eventHandlers.contains(kEventGeneric))
		return;

	const Symbol sym = _eventHandlers[kEventGeneric];
	for (LEvent event : { kEventExitFrame, kEventMouseUp }) {
		if (!_eventHandlers.contains(event)) {
			_eventHandlers[event] = sym;
			_functionHandlers[g_lingo->_eventHandlerTypes[event]] = sym;
		}
	}
}

Symbol ScriptContext::getMethod(const Common::String &methodName) {
	Symbol sym;

	if (_functionHandlers.contains(methodName)) {
		sym = _functionHandlers[methodName];
		sym.target = this;
		return sym;
	}

	sym = Object<ScriptContext>::getMethod(methodName);
	if (sym.type != VOIDSYM)
		return sym;

	return getAncestorMethod(methodName);
}

Symbol ScriptContext::getAncestorMethod(const Common::String &methodName) {
	Symbol sym;
	if (_objType == kScriptObj) {
		if (_properties.contains("ancestor") && _properties["ancestor"].type == OBJECT
				&& (_properties["ancestor"].u.obj->getObjType() & (kScriptObj | kXtraObj))) {
			// ancestor method
			sym = _properties["ancestor"].u.obj->getMethod(methodName);
			if (sym.type != VOIDSYM)
				debugC(3, kDebugLingoExec, "Calling method '%s' on ancestor: <%s>", methodName.c_str(), _properties["ancestor"].asString(true).c_str());
		}
	}

	return sym;
}

bool ScriptContext::hasProp(const Common::String &propName) {
	if (_disposed) {
		error("Property '%s' accessed on disposed object <%s>", propName.c_str(), Datum(this).asString(true).c_str());
	}
	if (_properties.contains(propName)) {
		return true;
	}
	if (_objType == kScriptObj) {
		if (_properties.contains("ancestor") && _properties["ancestor"].type == OBJECT
				&& (_properties["ancestor"].u.obj->getObjType() & (kScriptObj | kXtraObj))) {
			return _properties["ancestor"].u.obj->hasProp(propName);
		}

		// This is used by behaviors, since D7 the property exists
		if (g_director->getVersion() < 700 && propName.equalsIgnoreCase("spriteNum")) {
			return true;
		}
	}

	return false;
}

Datum ScriptContext::getProp(const Common::String &propName) {
	if (_disposed) {
		error("Property '%s' accessed on disposed object <%s>", propName.c_str(), Datum(this).asString(true).c_str());
	}
	if (_properties.contains(propName)) {
		return _properties[propName];
	}
	if (_objType == kScriptObj) {
		if (_properties.contains("ancestor") && _properties["ancestor"].type == OBJECT
				&& (_properties["ancestor"].u.obj->getObjType() & (kScriptObj | kXtraObj))) {
			debugC(3, kDebugLingoExec, "Getting prop '%s' from ancestor: <%s>", propName.c_str(), _properties["ancestor"].asString(true).c_str());
			return _properties["ancestor"].u.obj->getProp(propName);
		}

		// This is used by behaviors, since D7 the property exists
		if (g_director->getVersion() < 700 && propName.equalsIgnoreCase("spriteNum")) {
			return Datum((int)g_director->getCurrentMovie()->_currentSpriteNum);
		}
	}
	_propertyNames.push_back(propName);
	return _properties[propName]; // return new property
}

Common::String ScriptContext::getPropAt(uint32 index) {
	uint32 target = 1;
	for (auto &it : _propertyNames) {
		if (target == index) {
			return it;
		}
		target += 1;
	}
	return Common::String();
}

uint32 ScriptContext::getPropCount() {
	return _propertyNames.size();
}

void ScriptContext::setProp(const Common::String &propName, const Datum &value, bool force) {
	if (_disposed) {
		error("Property '%s' accessed on disposed object <%s>", propName.c_str(), Datum(this).asString(true).c_str());
	}
	if (_properties.contains(propName)) {
		_properties[propName] = value;
		return;
	}
	if (force) {
		// used by e.g. the script compiler to add properties
		_propertyNames.push_back(propName);
		_properties[propName] = value;
	} else if (_objType == kScriptObj) {
		if (_properties.contains("ancestor") && _properties["ancestor"].type == OBJECT
				&& (_properties["ancestor"].u.obj->getObjType() & (kScriptObj | kXtraObj))) {
			debugC(3, kDebugLingoExec, "Getting prop '%s' from ancestor: <%s>", propName.c_str(), _properties["ancestor"].asString(true).c_str());
			_properties["ancestor"].u.obj->setProp(propName, value, force);
		}
	} else if (_objType == kFactoryObj) {
		// D3 style anonymous objects/factories, set whatever properties you like
		_propertyNames.push_back(propName);
		_properties[propName] = value;
	}
}

void ScriptContext::addProp(const Common::String &propName, const Datum &value) {
	if (!_properties.contains(propName))
		_numAddedProps++;
	setProp(propName, value, true);
}

Common::String ScriptContext::formatFunctionList(const char *prefix) {
	Common::String result;
	for (auto it = _functionHandlers.begin(); it != _functionHandlers.end(); ++it) {
		result += Common::String::format("%s%s\n", prefix, g_lingo->formatFunctionName(it->_value).c_str());
	}
	return result;
}



// Core objects of Director 10

// The movie passes everything else on to its movie scripts
static const struct {
	const char *object;
	const char *methods;
	const char *props;	// Those which "the" has as well. Older ones are not here
	uint16 version;
} coreObjects[] = {
	{ "_movie", nullptr, " aboutInfo active3dRenderer activeCastLib actorList allowCustomCaching allowGraphicMenu allowSaveLocal allowTransportControl "
		"allowVolumeControl allowZooming beepOn buttonStyle centerStage checkBoxAccess checkBoxType copyrightInfo displayTemplate editShortCutsEnabled "
		"enableInkmodeLimitations exitLock fileFreeSize fileSize fixStageSize frame frameLabel framePalette frameScript frameSound1 frameSound2 "
		"frameTempo frameTransition idleHandlerPeriod idleLoadMode idleLoadPeriod idleLoadTag idleReadChunkSize imageCompression imageQuality "
		"keyboardFocusSprite lastChannel lastFrame movieAboutInfo movieCopyrightInfo movieFileFreeSize movieFileSize movieFileVersion "
		"movieImageCompression movieImageQuality movieName moviePath movieXtraList name paletteMapping path pauseState preferred3dRenderer "
		"preloadEventAbort score scoreSelection scriptExecutionStyle selection selEnd selStart stage timeoutList timer trace traceLoad traceLogFile "
		"traceScript updateLock updateMovieEnabled useFastQuads window xtraList ", 1000 },
	{ "_player", " windowPresent externalParamName externalParamValue flushInputEvents updateStage quit alert open setPref getPref appMinimize cursor installMenu ",
		" activeWindow alertHook applicationName applicationPath currentSpriteNum digitalVideoTimeScale disableImagingTransformation "
		"emulateMultiButtonMouse externalParamCount frontWindow inlineImeEnabled itemDelimiter lastClick lastEvent lastKey lastRoll netPresent "
		"netThrottleTicks organizationName productName productVersion runMode safePlayer searchCurrentFolder searchPath searchPathList searchPaths "
		"serialNumber switchColorDepth traceScript userName windowList xtraList xtras ", 1000 },
	{ "_sound", " channel beep puppetSound soundBusy ", " soundDevice soundDeviceList soundEnabled soundKeepDevice soundLevel soundMixMedia ", 1000 },
	{ "_mouse", "", " clickLoc clickOn doubleClick mouseChar mouseDown mouseH mouseItem mouseLine mouseLoc mouseMember mouseUp mouseV mouseWord "
		"rightMouseDown rightMouseUp stillDown ", 1000 },
	{ "_key", " keyPressed ", " commandDown controlDown key keyCode optionDown shiftDown ", 1000 },
	{ "_system", " date getInstalledCharSets getSystemCharSet isCharSetInstalled restart shutDown ticks time ",
		" colorDepth deskTopRectList environment environmentPropList freeBlock freeBytes memorySize milliSeconds randomSeed ", 1000 },
	{ "_global", " clearGlobals showGlobals ", "", 1000 },
	// For phones: without these sensors Director has zeros. registerGesture() of _touches is an error there
	{ "_accelerometer", "", "", 1200 },
	{ "_gyroscope", "", "", 1200 },
	{ "_touches", "", "", 1200 }
};

static bool isInList(const char *list, const Common::String &name) {
	Common::String names(list), key = " " + name + " ";
	names.toLowercase();
	key.toLowercase();
	return names.contains(key);
}

// Makes a window the current one for a while
class WindowSwitch {
public:
	WindowSwitch(Window *window) : _old(g_director->getCurrentWindow()) {
		if (window && window != _old) {
			window->ensureMovieIsLoaded();
			if (window->getCurrentMovie())
				change(window);
		}
	}
	~WindowSwitch() { change(_old); }

private:
	void change(Window *window) {
		Window *current = g_director->getCurrentWindow();
		if (current == window)
			return;
		current->moveLingoState(window);
		g_director->setCurrentWindow(window);
	}

	Window *_old;
};

CoreObject::CoreObject(const Common::String &name, Window *window) : Object<CoreObject>(name), _window(window) {
	_objType = kValueObj;
	_name.toLowercase();
	if (window)
		_ref = Datum(window);
}

bool CoreObject::equals(const AbstractObject *obj) const {
	const CoreObject *other = dynamic_cast<const CoreObject *>(obj);
	return other && _name == other->_name && _window == other->_window;
}

bool CoreObject::isCoreObject(const Common::String &name) {
	for (const auto &it : coreObjects)
		if (name.equalsIgnoreCase(it.object))
			return g_director->getVersion() >= it.version;
	return false;
}

bool CoreObject::call(const Common::String &name, int nargs, bool allowRetVal) {
	if (!_window || _window == g_director->getCurrentWindow())
		return callInWindow(name, nargs, allowRetVal);

	// A handler of another window has to end before the window is left
	const Datum keep(this);
	WindowSwitch change(_window);
	const uint frame = g_lingo->_state->callstack.size();
	if (!callInWindow(name, nargs, allowRetVal))
		return false;
	if (g_lingo->_state->callstack.size() > frame)
		g_lingo->execute(frame);

	return true;
}

bool CoreObject::callInWindow(const Common::String &name, int nargs, bool allowRetVal) {
	const bool isMovie = _name == "_movie", isPlayer = _name == "_player";
	Common::String method = name;
	int dropped = 1;

	if (name.equalsIgnoreCase("getPropRef") || name.equalsIgnoreCase("getProp") || name.equalsIgnoreCase("count")) {
		// _movie.member[1], _movie.member.count
		const Datum prop = nargs > 1 ? g_lingo->peek(nargs - 2) : Datum();
		if (prop.type != SYMBOL || !isInList(isMovie ? " member castLib sprite channel script " : isPlayer ? " sound xtra window " : "", *prop.u.s))
			return false;

		if (name.equalsIgnoreCase("count")) {
			Datum count(0), id;
			Movie *movie = g_director->getCurrentMovie();
			if (prop.u.s->equalsIgnoreCase("member"))
				count = g_lingo->getMembersNum(DEFAULT_CAST_LIB);
			else if (prop.u.s->equalsIgnoreCase("castLib"))
				count = (int)movie->getCasts()->size();
			else if (prop.u.s->equalsIgnoreCase("sprite") || prop.u.s->equalsIgnoreCase("channel"))
				count = g_lingo->getTheEntity(kTheLastChannel, id, kTheNOField);
			else if (!prop.u.s->equalsIgnoreCase("sound")) {
				const Datum list = g_lingo->getTheEntity(prop.u.s->equalsIgnoreCase("xtra") ? kTheXtraList : kTheWindowList, id, kTheNOField);
				count = list.type == ARRAY ? (int)list.u.farr->arr.size() : 0;
			}

			g_lingo->dropStack(nargs);
			if (allowRetVal)
				g_lingo->push(count);
			return true;
		}

		if (nargs < 3)
			return false;

		method = *prop.u.s;
		dropped = 2;
	} else if (isMovie) {
		if (isInList(" ilk return put trace list string integerP objectP floatP symbolP voidP pictureP vectorP listP ", name))
			return false;
		if (name.equalsIgnoreCase("newMember"))
			method = "new";
	} else {
		for (const auto &it : coreObjects)
			if (_name == it.object && !isInList(it.methods, name))
				return false;
		if (name.equalsIgnoreCase("channel"))
			method = "sound";
	}

	for (int i = 0; i < dropped; i++)
		g_lingo->_state->stack.remove_at(g_lingo->_state->stack.size() - nargs--);

	// A handler of the same name does not replace the built-in one here
	SymbolHash &builtins = allowRetVal && g_lingo->_builtinFuncs.contains(method) ? g_lingo->_builtinFuncs : g_lingo->_builtinCmds;
	if (builtins.contains(method))
		LC::call(builtins[method], nargs, allowRetVal);
	else
		LC::call(method, nargs, allowRetVal);

	return true;
}

ChannelObject::ChannelObject(int channelId) : Object<ChannelObject>("channel"), _channelId(channelId) {
	_objType = kValueObj;
}

bool ChannelObject::equals(const AbstractObject *obj) const {
	const ChannelObject *other = dynamic_cast<const ChannelObject *>(obj);
	return other && other->_channelId == _channelId;
}

bool ChannelObject::hasProp(const Common::String &propName) {
	return isInList(" name number sprite scripted visible ", propName);
}

Datum ChannelObject::getProp(const Common::String &propName) {
	Datum sprite(_channelId);
	if (propName.equalsIgnoreCase("name"))
		return g_director->getCurrentMovie()->getScore()->_channelNames.getValOrDefault(_channelId);
	if (propName.equalsIgnoreCase("number"))
		return _channelId;
	if (propName.equalsIgnoreCase("scripted"))
		return g_lingo->getTheSprite(sprite, kThePuppet).asInt();
	if (propName.equalsIgnoreCase("visible"))
		return g_lingo->getTheSprite(sprite, kTheVisible);

	if (propName.equalsIgnoreCase("sprite")) {
		sprite.type = SPRITEREF;
		return sprite;
	}

	g_lingo->lingoError("Property not found: %s", propName.c_str());

	return Datum();
}

void ChannelObject::setProp(const Common::String &propName, const Datum &value, bool force) {
	if (propName.equalsIgnoreCase("visible")) {
		Datum sprite(_channelId), visible(value);
		g_lingo->setTheSprite(sprite, kTheVisible, visible);
	} else {
		// shortcut: the name can be set while the score is recorded
		g_lingo->lingoError("%s: %s", hasProp(propName) ? "Cannot set property" : "Property not found", propName.c_str());
	}
}

// Some properties have another name than with "the"
static Common::String getCoreEntity(const Common::String &object, const Common::String &propName) {
	if (object == "_movie" && propName.equalsIgnoreCase("name"))
		return "movieName";
	if (object == "_movie" && propName.equalsIgnoreCase("path"))
		return "moviePath";
	if (object == "_movie" && propName.equalsIgnoreCase("fileSize"))
		return "movieFileSize";
	if (object == "_movie" && propName.equalsIgnoreCase("fileFreeSize"))
		return "movieFileFreeSize";
	if (object == "_movie" && (propName.equalsIgnoreCase("aboutInfo") || propName.equalsIgnoreCase("copyrightInfo") ||
			propName.equalsIgnoreCase("imageCompression") || propName.equalsIgnoreCase("imageQuality")))
		return "movie" + propName;
	if (object == "_movie" && propName.equalsIgnoreCase("xtraList"))
		return "movieXtraList";
	if (object == "_player" && propName.equalsIgnoreCase("searchPathList"))
		return "searchPaths";
	if (propName.equalsIgnoreCase("traceScript"))
		return "trace";

	return propName;
}

// Settings which only the core objects have. They keep their values, but have no effect here
static const struct {
	const char *object;
	const char *name;
	int value;
	bool isFloat;
	uint16 version;
} coreSettings[] = {
	{ "_movie", "enableFlashLingo", 1, false, 1000 },
	{ "_movie", "enableSecurityDialog", 0, false, 1150 },
	{ "_movie", "stereoscopyParallaxDiff", 0, true, 1200 },
	{ "_player", "debugPlaybackEnabled", 0, false, 1000 }
};

static int findCoreSetting(const Common::String &object, const Common::String &propName) {
	for (int i = 0; i < ARRAYSIZE(coreSettings); i++)
		if (object == coreSettings[i].object && propName.equalsIgnoreCase(coreSettings[i].name) && g_director->getVersion() >= coreSettings[i].version)
			return i;
	return -1;
}

// Properties which no "the" has, and which cannot be set
static const char *getCoreReadOnly(const Common::String &object) {
	if (object == "_accelerometer" || object == "_gyroscope")
		return " x y z ";
	if (object == "_touches")
		return " alltouches ";
	if (object == "_movie")
		return " fileVersion image markerList ";
	if (object == "_player")
		return " scriptingXtraList mediaXtraList toolXtraList transitionXtraList ";

	return "";
}

bool CoreObject::hasProp(const Common::String &propName) {
	if (_name == "_global" || findCoreSetting(_name, propName) != -1 || isInList(getCoreReadOnly(_name), propName))
		return true;
	for (const auto &it : coreObjects)
		if (_name == it.object)
			return isInList(it.props, propName) && g_lingo->_theEntities.contains(getCoreEntity(_name, propName));
	return false;
}

Datum CoreObject::getProp(const Common::String &propName) {
	WindowSwitch change(_window);
	if (_name == "_global")
		return g_lingo->_globalvars.getValOrDefault(propName);

	const int setting = findCoreSetting(_name, propName);
	if (setting != -1) {
		const double value = g_lingo->_coreSettings.getValOrDefault(coreSettings[setting].name, coreSettings[setting].value);
		return coreSettings[setting].isFloat ? Datum(value) : Datum((int)value);
	}

	if (isInList(getCoreReadOnly(_name), propName)) {
		Movie *movie = g_director->getCurrentMovie();
		if (propName.equalsIgnoreCase("fileVersion"))
			return Common::String::format("%d", humanVersion(movie->getCast()->_version));
		if (propName.equalsIgnoreCase("image"))
			return g_director->getCurrentWindow()->getProp(propName);
		if (propName.size() == 1)	// x, y and z of the sensors
			return Datum(0.0);

		Datum list;
		if (propName.equalsIgnoreCase("markerList")) {
			list = movie->getScore()->getMarkerList();
		} else if (propName.equalsIgnoreCase("scriptingXtraList")) {
			list = g_lingo->getXtraList();
		} else {
			// shortcut: we don't tell the xtras for members and transitions from the others.
			// There are also never any touches.
			list.type = ARRAY;
			list.u.farr = new FArray;
		}

		return list;
	}

	const Common::String entity = getCoreEntity(_name, propName);
	Datum id;

	return g_lingo->_theEntities.contains(entity) ? g_lingo->getTheEntity(g_lingo->_theEntities[entity]->entity, id, kTheNOField) : Datum();
}

void CoreObject::setProp(const Common::String &propName, const Datum &value, bool force) {
	WindowSwitch change(_window);
	if (_name == "_global") {
		g_lingo->_globalvars[propName] = value;
		return;
	}

	const int setting = findCoreSetting(_name, propName);
	if (setting != -1) {
		if (!coreSettings[setting].isFloat)
			g_lingo->_coreSettings[coreSettings[setting].name] = value.asInt() != 0;
		else if (value.isNumeric())
			g_lingo->_coreSettings[coreSettings[setting].name] = value.asFloat();

		return;
	}
	if (isInList(getCoreReadOnly(_name), propName)) {
		g_lingo->lingoError("Cannot set property: %s", propName.c_str());
		return;
	}

	const Common::String entity = getCoreEntity(_name, propName);
	if (g_lingo->_theEntities.contains(entity)) {
		Datum id, val = value;
		g_lingo->setTheEntity(g_lingo->_theEntities[entity]->entity, id, kTheNOField, val);
	}
}
GlobalsObject::GlobalsObject() : Object<GlobalsObject>("instance") {	// Its ilk
	_objType = kValueObj;
}

bool GlobalsObject::equals(const AbstractObject *obj) const {
	return dynamic_cast<const GlobalsObject *>(obj) != nullptr;
}

bool GlobalsObject::hasProp(const Common::String &propName) {
	return g_lingo->_globalvars.contains(propName);
}

Datum GlobalsObject::getProp(const Common::String &propName) {
	return g_lingo->_globalvars.getValOrDefault(propName);
}

void GlobalsObject::setProp(const Common::String &propName, const Datum &value, bool force) {
	g_lingo->_globalvars[propName] = value;
}

Common::String GlobalsObject::getPropAt(uint32 index) {
	for (const auto &it : g_lingo->_globalvars)
		if (!--index)
			return it._key;
	return "";
}

uint32 GlobalsObject::getPropCount() {
	return g_lingo->_globalvars.size();
}

// Object array

void LM::m_get(int nargs) {
	ScriptContext *me = static_cast<ScriptContext *>(g_lingo->_state->me.u.obj);
	Datum indexD = g_lingo->pop();
	uint index = MAX(0, indexD.asInt());
	if (me->_objArray.contains(index)) {
		g_lingo->push(me->_objArray[index]);
	} else {
		g_lingo->push(Datum(0));
	}
}

void LM::m_put(int nargs) {
	ScriptContext *me = static_cast<ScriptContext *>(g_lingo->_state->me.u.obj);
	Datum value = g_lingo->pop();
	Datum indexD = g_lingo->pop();
	uint index = MAX(0, indexD.asInt());
	me->_objArray[index] = value;
}

// Other

void LM::m_perform(int nargs) {
	bool allowRetVal = g_lingo->pop().asInt() != 0; // Pop allowRetVal that should be used for the LC::Call

	// Lingo doesn't seem to bother cloning the object when
	// mNew is called with mPerform
	Datum d(g_lingo->_state->me);
	AbstractObject *me = d.u.obj;
	Datum methodName = g_lingo->_state->stack.remove_at(g_lingo->_state->stack.size() - nargs); // Take method name out of stack
	Symbol funcSym = me->getMethod(*methodName.u.s);
	// Object methods expect the first argument to be the object
	g_lingo->_state->stack.insert_at(g_lingo->_state->stack.size() - nargs + 1, d);
	LC::call(funcSym, nargs, allowRetVal);

	if (allowRetVal) {
		// If the method expects a return value, push dummy on stack
		g_lingo->pushVoid();
	}
}

// XObject

void LM::m_describe(int nargs) {
	warning("STUB: m_describe");
}

void LM::m_instanceRespondsTo(int nargs) {
	AbstractObject *me = g_lingo->_state->me.u.obj;
	Datum d = g_lingo->pop();
	Common::String methodName = d.asString();

	if (me->getMethod(methodName).type != VOIDSYM) {
		g_lingo->push(Datum(1));
	} else {
		g_lingo->push(Datum(0));
	}
}

void LM::m_messageList(int nargs) {
	warning("STUB: m_messageList");
	g_lingo->push(Datum(""));
}

void LM::m_name(int nargs) {
	AbstractObject *me = g_lingo->_state->me.u.obj;
	g_lingo->push(me->getName());
}

void LM::m_respondsTo(int nargs) {
	AbstractObject *me = g_lingo->_state->me.u.obj;
	Datum d = g_lingo->pop();
	Common::String methodName = d.asString();

	// TODO: Check inheritance level
	if (me->getMethod(methodName).type != VOIDSYM) {
		g_lingo->push(Datum(1));
	} else {
		g_lingo->push(Datum(0));
	}
}

static Datum makeSymbol(const char *name) {
	Datum d = Common::String(name);
	d.type = SYMBOL;
	return d;
}

// Both without the ancestor
void LM::m_handler(int nargs) {
	const ScriptContext *me = static_cast<ScriptContext *>(g_lingo->_state->me.u.obj);
	const Datum name = g_lingo->pop();
	if (name.type != SYMBOL && name.type != STRING) {
		g_lingo->lingoError("Symbol expected");
		return;
	}
	g_lingo->push(Datum(me->_functionHandlers.contains(name.asString()) ? 1 : 0));
}

void LM::m_handlers(int nargs) {
	const ScriptContext *me = static_cast<ScriptContext *>(g_lingo->_state->me.u.obj);
	Datum list;
	list.type = ARRAY;
	list.u.farr = new FArray;
	for (auto &it : me->_definedNames)
		list.u.farr->arr.push_back(makeSymbol(it.c_str()));
	g_lingo->push(list);
}

// Creates an instance without its handler "new"
void LM::m_rawNew(int nargs) {
	AbstractObject *me = g_lingo->_state->me.u.obj;
	g_lingo->dropStack(nargs);
	if (me->getInheritanceLevel() > 1) {
		g_lingo->lingoError("Handler not found in object");
		g_lingo->pushVoid();
		return;
	}

	g_lingo->push(me->clone());
}

// Window

Common::String Window::asString() {
	if (g_director->getStage() == this)
		return g_director->getVersion() >= 1000 ? "(window \"stage\")" : "(the stage)";
	return "(window \"" + getName() + "\")";
}

static const char *const titlebarOptions[] = { "icon", "visible", "closebox", "minimizebox", "maximizebox", "sideTitlebar", nullptr };
static const char *const appearanceOptions[] = { "mask", "border", "metal", "dragRegionMask", "shadow", "liveresize", nullptr };
static const char *const otherOptions[] = { "dockingEnabled", "resizable", "type", nullptr };

static const struct {
	const char *name;
	WindowFlag flag;
} windowFlags[] = {
	{ "resizable", kWindowFlagResizable },
	{ "dockingEnabled", kWindowFlagDocking },
	{ "closebox", kWindowFlagCloseBox },
	{ "maximizebox", kWindowFlagMaximizeBox },
	{ "minimizebox", kWindowFlagMinimizeBox },
	{ "visible", kWindowFlagTitlebar },
	{ "shadow", kWindowFlagShadow },
	{ "liveresize", kWindowFlagLiveResize },
	{ "sideTitlebar", kWindowFlagSideTitlebar },
	{ "metal", kWindowFlagMetal },
	{ "systemTrayIcon", kWindowFlagSystemTrayIcon }
};

static bool isOption(const char *const *names, const Common::String &name) {
	for (; *names; names++) {
		if (name.equalsIgnoreCase(*names))
			return true;
	}
	return false;
}

static const char *getWindowTemplateType(const Cast *cast) {
	if (cast->_version >= kFileVer1000 && cast->_windowTemplateType == kWindowTemplateTool)
		return "tool";
	return cast->_version >= kFileVer1000 && cast->_windowTemplateType == kWindowTemplateDialog ? "dialog" : "document";
}

static const char *getWindowTemplateBorder(const Cast *cast) {
	return cast->_version >= kFileVer1000 && cast->_windowTemplateBorder == 1 ? "line" : "none";
}

static const char *const templateOptions[] = { "title", "type", "resizable", "dockingenabled", "systemTrayIcon", "systemTrayTooltip", "titlebarOptions", "appearanceOptions", nullptr };

WindowOptions::WindowOptions(Window *window, const char *const *names, bool isTemplate) : Object<WindowOptions>("propList"),
		_window(window), _ref(window), _names(names), _isTemplate(isTemplate) {
	_objType = kValueObj;
}

Common::String WindowOptions::asString() {
	Common::String result = "[";
	for (const char *const *name = _names; *name; name++) {
		if (name != _names)
			result += ", ";
		result += Common::String::format("#%s: %s", *name, getProp(*name).asString(true).c_str());
	}
	return result + "]";
}

bool WindowOptions::equals(const AbstractObject *obj) const {
	const WindowOptions *other = dynamic_cast<const WindowOptions *>(obj);
	return other && other->_window == _window && other->_names == _names && other->_isTemplate == _isTemplate;
}

bool WindowOptions::hasProp(const Common::String &propName) {
	return isOption(_names, propName);
}

Common::String WindowOptions::getPropAt(uint32 index) {
	return index > 0 && index <= getPropCount() ? _names[index - 1] : "";
}

uint32 WindowOptions::getPropCount() {
	uint32 count = 0;
	while (_names[count])
		count++;
	return count;
}

Datum WindowOptions::getProp(const Common::String &propName) {
	if (!_isTemplate)
		return _window->_options.getValOrDefault(propName);

	const Movie *movie = _window->getCurrentMovie();
	const Cast *cast = movie ? movie->getCast() : nullptr;
	if (!cast)
		return Datum();
	if (propName.equalsIgnoreCase("title"))
		return movie->_windowTitle;
	if (propName.equalsIgnoreCase("systemTrayTooltip"))
		return movie->_windowTrayTooltip;
	if (propName.equalsIgnoreCase("type"))
		return makeSymbol(getWindowTemplateType(cast));
	if (propName.equalsIgnoreCase("border"))
		return makeSymbol(getWindowTemplateBorder(cast));
	if (propName.equalsIgnoreCase("icon"))
		return cast->_windowIconId;
	if (propName.equalsIgnoreCase("mask"))
		return cast->_windowMaskId;
	if (propName.equalsIgnoreCase("dragRegionMask"))
		return cast->_windowDragRegionMaskId;
	if (propName.equalsIgnoreCase("titlebarOptions"))
		return Datum(new WindowOptions(_window, titlebarOptions, true));
	if (propName.equalsIgnoreCase("appearanceOptions"))
		return Datum(new WindowOptions(_window, appearanceOptions, true));

	for (const auto &it : windowFlags) {
		if (propName.equalsIgnoreCase(it.name))
			return (cast->_windowFlags & it.flag) ? 1 : 0;
	}

	return Datum();
}

void WindowOptions::setProp(const Common::String &propName, const Datum &value, bool force) {
	if (!hasProp(propName))
		g_lingo->lingoError("Property not found: %s", propName.c_str());
	else if (_isTemplate)
		setTemplateOption(propName, value);
	else
		_window->setOption(propName, value);
}

void WindowOptions::setTemplateOption(const Common::String &name, const Datum &value) {
	Movie *movie = _window->getCurrentMovie();
	Cast *cast = movie ? movie->getCast() : nullptr;
	if (!cast)
		return;

	if (name.equalsIgnoreCase("title") || name.equalsIgnoreCase("systemTrayTooltip")) {
		if (value.type != STRING) {
			g_lingo->lingoError("String expected");
			return;
		}

		// Since Director 11 the title goes to the tooltip
		if (name.equalsIgnoreCase("title") && g_director->getVersion() < 1100)
			movie->_windowTitle = value.asString();
		else
			movie->_windowTrayTooltip = value.asString();

		movie->_isWindowTitleChanged = true;
	} else if (name.equalsIgnoreCase("type") || name.equalsIgnoreCase("border")) {
		const Common::String symbol = value.type == SYMBOL || value.type == STRING ? value.asString() : "";
		const bool isType = name.equalsIgnoreCase("type");
		if (symbol.empty() || (!isType && !symbol.equalsIgnoreCase("none") && !symbol.equalsIgnoreCase("line"))) {
			g_lingo->lingoError("Wrong type: %s", value.asString(true).c_str());
			return;
		}

		if (isType)
			cast->_windowTemplateType = symbol.equalsIgnoreCase("tool") ? kWindowTemplateTool : symbol.equalsIgnoreCase("dialog") ? kWindowTemplateDialog : kWindowTemplateDocument;
		else
			cast->_windowTemplateBorder = symbol.equalsIgnoreCase("line") ? 1 : 0;
	} else if (name.equalsIgnoreCase("icon") || name.equalsIgnoreCase("mask") || name.equalsIgnoreCase("dragRegionMask")) {
		if (value.type != CASTREF)
			return;

		(name.equalsIgnoreCase("icon") ? cast->_windowIconId : name.equalsIgnoreCase("mask") ? cast->_windowMaskId : cast->_windowDragRegionMaskId) = *value.u.cast;
	} else {
		for (const auto &it : windowFlags) {
			if (!name.equalsIgnoreCase(it.name))
				continue;

			if (value.type != INT && value.type != FLOAT) {
				g_lingo->lingoError("Integer expected");
				return;
			}

			cast->_windowFlags = value.asInt() ? cast->_windowFlags | it.flag : cast->_windowFlags & ~it.flag;
		}
	}

	cast->_hasChangedSettings = true;
}

Datum WindowOptions::getTemplate(Window *window) {
	return Datum(new WindowOptions(window, templateOptions, true));
}

// Sets those of the properties in the list which the object has
void WindowOptions::merge(AbstractObject *target, const Datum &list) {
	static const char *const names[] = { "title", "fileName", "type", "visible", "resizable", "systemTrayIcon", "systemTrayTooltip", "name", "bgColor",
		"rect", "drawRect", "windowType", "dockingEnabled", nullptr };

	if (list.type != PARRAY)
		return;

	for (const auto &it : list.u.parr->arr) {
		if (it.p.type != SYMBOL && it.p.type != STRING)
			continue;

		const Common::String name = it.p.asString();
		if (name.equalsIgnoreCase("titlebarOptions") || name.equalsIgnoreCase("appearanceOptions")) {
			if (it.v.type != PARRAY)
				continue;

			const Datum options = target->getProp(name);
			for (const auto &option : it.v.u.parr->arr) {
				if ((option.p.type == SYMBOL || option.p.type == STRING) && options.u.obj->hasProp(option.p.asString()))
					options.u.obj->setProp(option.p.asString(), option.v);
			}
		} else if (isOption(names, name) && target->hasProp(name)) {
			target->setProp(name, it.v);
		}
	}
}

static WindowOptions *getOptions() {
	return static_cast<WindowOptions *>(g_lingo->_state->me.u.obj);
}

static void m_optionsGetAt(int nargs) {
	WindowOptions *me = getOptions();
	const Datum index = g_lingo->pop();
	const Common::String name = index.type == SYMBOL || index.type == STRING ? index.asString() : me->getPropAt(index.asInt());
	if (me->hasProp(name)) {
		g_lingo->push(me->getProp(name));
	} else {
		g_lingo->lingoError("Property not found: %s", index.asString(true).c_str());
		g_lingo->pushVoid();
	}
}

static void m_optionsGetPropAt(int nargs) {
	WindowOptions *me = getOptions();
	const int index = g_lingo->pop().asInt();
	if (index > 0 && index <= (int)me->getPropCount()) {
		g_lingo->push(makeSymbol(me->getPropAt(index).c_str()));
	} else {
		g_lingo->lingoError("Index out of range");
		g_lingo->pushVoid();
	}
}

static void m_optionsFindPos(int nargs) {
	WindowOptions *me = getOptions();
	const Common::String name = g_lingo->pop().asString();
	for (uint32 i = 1; i <= me->getPropCount(); i++) {
		if (name.equalsIgnoreCase(me->getPropAt(i))) {
			g_lingo->push((int)i);
			return;
		}
	}

	g_lingo->pushVoid();
}

// Only a number is an index here
static void m_optionsSetAt(int nargs) {
	WindowOptions *me = getOptions();
	const Datum value = g_lingo->pop(), index = g_lingo->pop();
	if (index.type == INT && me->hasProp(me->getPropAt(index.u.i)))
		me->setProp(me->getPropAt(index.u.i), value);
	g_lingo->pushVoid();
}

static void m_optionsSetaProp(int nargs) {
	WindowOptions *me = getOptions();
	const Datum value = g_lingo->pop();
	const Common::String name = g_lingo->pop().asString();
	if (me->hasProp(name))
		me->setProp(name, value);
	g_lingo->pushVoid();
}

static void m_optionsSetProp(int nargs) {
	const Datum value = g_lingo->pop();
	getOptions()->setProp(g_lingo->pop().asString(), value);
	g_lingo->pushVoid();
}

// The copy has the same movie or window
static void m_optionsDuplicate(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(g_lingo->_state->me);
}

// The options are always the same ones
static void m_optionsIgnore(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->pushVoid();
}

static const MethodProto optionsMethods[] = {
	{ "getAt",					m_optionsGetAt,				1, 1,	1000 },
	{ "getProp",				m_optionsGetAt,				1, 1,	1000 },
	{ "getaProp",				m_optionsGetAt,				1, 1,	1000 },
	{ "getPropAt",				m_optionsGetPropAt,			1, 1,	1000 },
	{ "findPos",				m_optionsFindPos,			1, 1,	1000 },
	{ "setAt",					m_optionsSetAt,				2, 2,	1000 },
	{ "setaProp",				m_optionsSetaProp,			2, 2,	1000 },
	{ "setProp",				m_optionsSetProp,			2, 2,	1000 },
	{ "duplicate",				m_optionsDuplicate,			0, 0,	1000 },
	{ "addProp",				m_optionsIgnore,			-1, 0,	1000 },
	{ "append",					m_optionsIgnore,			-1, 0,	1000 },
	{ "deleteAt",				m_optionsIgnore,			-1, 0,	1000 },
	{ "deleteAll",				m_optionsIgnore,			-1, 0,	1000 },
	{ "deleteProp",				m_optionsIgnore,			-1, 0,	1000 },
	{ "deleteOne",				m_optionsIgnore,			-1, 0,	1000 },
	{ nullptr, nullptr, 0, 0, 0 }
};

void WindowOptions::initMethods() {
	Object<WindowOptions>::initMethods(optionsMethods);
}

void Window::initOptions() {
	if (g_director->getVersion() < 1000 || !_options.empty())
		return;

	const Datum noMember(CastMemberID(0, 0));
	for (auto &it : { "icon", "mask", "dragRegionMask" })
		_options[it] = noMember;
	for (const auto &it : windowFlags)
		_options[it.name] = _isStage && (kWindowFlagsDefault & it.flag) ? 1 : 0;

	_options["border"] = makeSymbol("none");
	_options["type"] = makeSymbol("document");
	if (_isStage)
		updateBorderType();
}

// The first movie sets the options which no script has set before, the next
// ones set all. The movies which "go" opens in the same window set none.
void Window::takeOptions(Movie *movie) {
	if (_options.empty() || !_takesOptions)
		return;
	_takesOptions = false;
	const Cast *cast = movie->getCast();
	const auto isKept = [this](const char *name) { return !_hasMovieOptions && _changedOptions.contains(name); };

	for (const auto &it : windowFlags) {
		if (!isKept(it.name))
			_options[it.name] = (cast->_windowFlags & it.flag) != 0;
	}

	if (!isKept("icon"))
		_options["icon"] = cast->_windowIconId;
	if (!isKept("mask"))
		_options["mask"] = cast->_windowMaskId;
	if (!isKept("dragRegionMask"))
		_options["dragRegionMask"] = cast->_windowDragRegionMaskId;
	if (!isKept("border"))
		_options["border"] = makeSymbol(getWindowTemplateBorder(cast));

	if (!isKept("type")) {
		_options["type"] = makeSymbol(getWindowTemplateType(cast));
		if (!_isStage)
			setModal(cast->_windowTemplateType == kWindowTemplateDialog && cast->_version >= kFileVer1000);
	}

	if (!_isStage && !isKept("title") && cast->_version > kFileVer1000 + 1 && (!getOption("dockingEnabled") || !movie->_windowTitle.empty()))
		setTitle(movie->_windowTitle);
	_hasMovieOptions = true;
	reopenWithNewBorder();
}

void Window::setOption(const Common::String &name, const Datum &value) {
	Datum &option = _options[name];
	switch (option.type) {
	case INT:
		if (value.type != INT && value.type != FLOAT) {
			g_lingo->lingoError("Integer expected");
			return;
		}

		_changedOptions[name] = true;
		if (getOption(name.c_str()) == (value.asInt() != 0))
			return;

		option = value.asInt() != 0;
		break;

	case SYMBOL: {
		const bool isType = name.equalsIgnoreCase("type");
		const Common::String symbol = value.type == SYMBOL || value.type == STRING ? value.asString() : "";
		if (isType ? !symbol.equalsIgnoreCase("document") && !symbol.equalsIgnoreCase("tool") && !symbol.equalsIgnoreCase("dialog")
				: !symbol.equalsIgnoreCase("none") && !symbol.equalsIgnoreCase("line")) {
			g_lingo->lingoError("Wrong type: %s", value.asString(true).c_str());
			return;
		}

		_changedOptions[name] = true;
		if (symbol.equalsIgnoreCase(option.asString()))
			return;
		if (isType)
			setModal(symbol.equalsIgnoreCase("dialog"));
		option = makeSymbol(symbol.c_str());
		break;
	}

	default: {
		// shortcut: masks and icons are only kept, not used
		const CastMember *member = value.type == CASTREF ? _currentMovie ? _currentMovie->getCastMember(*value.u.cast) : nullptr : nullptr;
		if (member && member->_type == kCastBitmap) {
			_changedOptions[name] = true;
			option = value;
		}

		return;
	}
	}

	reopenWithNewBorder();
}

bool Window::hasProp(const Common::String &propName) {
	if (!_options.empty() && (propName.equalsIgnoreCase("titlebarOptions") || propName.equalsIgnoreCase("appearanceOptions") || isOption(otherOptions, propName)))
		return true;
	if (g_director->getVersion() >= 800 && propName.equalsIgnoreCase("image"))
		return true;
	if (g_director->getVersion() >= 1000 && propName.equalsIgnoreCase("movie"))
		return true;

	Common::String fieldName = Common::String::format("%d%s", kTheWindow, propName.c_str());
	return g_lingo->_theEntityFields.contains(fieldName) && hasField(g_lingo->_theEntityFields[fieldName]->field);
}

Datum Window::getProp(const Common::String &propName) {
	if (!_options.empty()) {
		if (propName.equalsIgnoreCase("titlebarOptions"))
			return Datum(new WindowOptions(this, titlebarOptions));
		if (propName.equalsIgnoreCase("appearanceOptions"))
			return Datum(new WindowOptions(this, appearanceOptions));
		if (isOption(otherOptions, propName))
			return _options[propName];
	}

	if (g_director->getVersion() >= 800 && propName.equalsIgnoreCase("image")) {
		ensureMovieIsLoaded();
		return Datum(new ImageObject(this));
	}

	if (g_director->getVersion() >= 1000 && propName.equalsIgnoreCase("movie"))
		return Datum(new CoreObject("_movie", this));

	Common::String fieldName = Common::String::format("%d%s", kTheWindow, propName.c_str());
	if (g_lingo->_theEntityFields.contains(fieldName)) {
		return getField(g_lingo->_theEntityFields[fieldName]->field);
	}

	warning("Window::getProp: unknown property '%s'", propName.c_str());
	return Datum();
}

void Window::setProp(const Common::String &propName, const Datum &value, bool force) {
	if (!_options.empty()) {
		const bool isTitlebar = propName.equalsIgnoreCase("titlebarOptions");
		if (isTitlebar || propName.equalsIgnoreCase("appearanceOptions")) {
			const char *const *names = isTitlebar ? titlebarOptions : appearanceOptions;

			WindowOptions *options = value.type == OBJECT ? dynamic_cast<WindowOptions *>(value.u.obj) : nullptr;
			if (!options || options->_names != names) {
				g_lingo->lingoError("Wrong type: %s", value.asString(true).c_str());
				return;
			}

			// shortcut: the values are copied, in the original both windows share them
			for (; *names; names++)
				setOption(*names, options->getProp(*names));
			return;
		}

		if (isOption(otherOptions, propName)) {
			setOption(propName, value);
			return;
		}
	}

	Common::String fieldName = Common::String::format("%d%s", kTheWindow, propName.c_str());
	if (g_lingo->_theEntityFields.contains(fieldName)) {
		setField(g_lingo->_theEntityFields[fieldName]->field, value);
		return;
	}

	warning("Window::setProp: unknown property '%s'", propName.c_str());
}

bool Window::hasField(int field) {
	const int version = g_director->getVersion();
	switch (field) {
	case kTheBgColor:
	case kTheColor:
	case kTheDrawRect:
	case kTheFileName:
	case kTheName:
	case kThePicture:
	case kTheRect:
	case kTheSizeState:
	case kTheSourceRect:
	case kTheTitle:
	case kTheVisible:
	case kTheWindowBehind:
	case kTheWindowInFront:
		return true;
	case kTheModal:
	case kTheTitleVisible:
		return version < 1000;
	case kTheWindowType:
		// Without any effect in older movies
		return version < 1000 || g_director->getCurrentMovie()->_version < kFileVer1000;
	default:
		break;
	}
	return false;
}

Datum Window::getField(int field) {
	switch (field) {
	case kTheName:
		if (g_director->getStage() == this)
			return g_director->getVersion() >= 1000 ? Datum(Common::String("stage")) : Datum(0);

		return getName();

	case kTheBgColor:
		ensureMovieIsLoaded();
		if (!_currentMovie)
			return Datum(new ColorObject((byte)0));
		if (_isStageColorRGB)
			return Datum(new ColorObject(_stageColorRGB[0], _stageColorRGB[1], _stageColorRGB[2]));

		return Datum(new ColorObject((byte)g_director->getColorIndex(_stageColor)));

	case kTheColor:
		return Datum(new ColorObject((byte)0));	// Always, it cannot be set

	case kTheTitle:
		return _title;

	case kTheTitleVisible:
		return _window->isTitleVisible();
	case kTheVisible:
		return isShown();

	case kTheWindowBehind:
	case kTheWindowInFront:
		return Datum(this);	// A bug of Director, the order of the windows makes no difference

	case kTheWindowType:
		return g_director->getVersion() >= 1000 ? -1 : getWindowType();

	case kTheRect:
		if (_window->isMinimized()) {
			const Common::Rect &bar = _window->getDimensions();
			return Common::Rect(bar.left, bar.top, bar.left, bar.top);
		}

		if (_isHiddenMinimized)
			return Common::Rect(-32000, -32000, -32000, -32000);

		return getStageRect();

	case kTheSizeState: {
		Datum d(isMinimized() ? "minimized" : _window->isZoomed() ? "maximized" : "normal");
		d.type = SYMBOL;
		return d;
	}

	case kTheModal:
		return getModal();
	case kTheFileName:
		return _fileName.empty() && !_isStage ? getName() : getFileName();

	case kTheDrawRect:
		ensureMovieIsLoaded();
		return Datum(getDrawRect());

	case kThePicture: {
		// What is shown at the moment, sprites are not updated for it
		ensureMovieIsLoaded();

		Datum d;
		d.type = PICTUREREF;
		d.u.picture = new PictureReference;
		d.u.picture->_picture = new Picture(*getSurface());
		return d;
	}

	case kTheSourceRect:
		// The place of the stage as it is saved in the file
		ensureMovieIsLoaded();
		return _currentMovie ? Datum(_currentMovie->_movieRect) : getStageRect();

	default:
		warning("Window::getField: unhandled field '%s'", g_lingo->field2str(field));
		return Datum();
	}
}

void Window::setField(int field, const Datum &value) {
	switch (field) {
	case kTheName:
		// Only for finding the window, the title stays
		_name = value.asString();
		break;

	case kTheBgColor: {
		// Other values are ignored
		ensureMovieIsLoaded();
		const ColorObject *color = LingoValues::toColor(value);
		if (!color || !_currentMovie)
			break;

		setBgColor(*color);
		break;
	}

	case kTheColor:
	case kTheWindowBehind:
	case kTheWindowInFront:
		g_lingo->lingoError("Cannot set this property");
		break;

	case kTheTitle:
		setTitle(value.asString());
		_changedOptions["title"] = true;
		break;
	case kTheTitleVisible:
		setTitleVisible((bool)value.asInt());
		break;
	case kTheVisible:
		if (value.asInt())
			show();
		else
			hide();
		break;
	case kTheWindowType:
		if (g_director->getVersion() < 1000)
			setWindowType(value.asInt());
		break;
	case kTheDrawRect:
		if (value.type == RECT) {
			ensureMovieIsLoaded();

			const Common::Array<Datum> &rect = value.u.farr->arr;
			Common::Rect area;	// Not by the constructor, as the edges can be in any order
			area.left = CLIP(rect[0].asInt(), -0x7fff, 0x7fff);
			area.top = CLIP(rect[1].asInt(), -0x7fff, 0x7fff);
			area.right = CLIP(rect[2].asInt(), -0x7fff, 0x7fff);
			area.bottom = CLIP(rect[3].asInt(), -0x7fff, 0x7fff);

			setDrawRect(area);
		} else {
			g_lingo->lingoError("Rect expected");
		}
		break;

	case kTheRect:
		setStageRect(value);
		break;
	case kTheModal:
		setModal((bool)value.asInt());
		break;
	case kTheFileName:
		setFileName(value.asString());
		break;
	default:
		warning("Window::setField: unhandled field '%s'", g_lingo->field2str(field));
		break;
	}
}

void LM::m_close(int nargs) {
	Window *me = static_cast<Window *>(g_lingo->_state->me.u.obj);
	me->hide();
}

void LM::m_forget(int nargs) {
	Window *me = static_cast<Window *>(g_lingo->_state->me.u.obj);
	FArray *windowList = g_lingo->_windowList.u.farr;

	int windowIndex = -1;
	for (int i = 0; i < (int)windowList->arr.size(); i++) {
		if (windowList->arr[i].type != OBJECT || windowList->arr[i].u.obj->getObjType() != kWindowObj)
			continue;

		Window *window = static_cast<Window *>(windowList->arr[i].u.obj);
		if (window == me) {
			windowIndex = i;
			break;
		}
	}

	if (windowIndex == -1) {
		warning("m_forget: me object %s not found in window list", g_lingo->_state->me.asString().c_str());
		return;
	}

	if (windowIndex < (int)windowList->arr.size())
		windowList->arr.remove_at(windowIndex);

	// remove me from global vars
	for (auto &it : g_lingo->_globalvars) {
		if (it._value.type != OBJECT || it._value.u.obj->getObjType() != kWindowObj)
			continue;

		if (it._value.u.obj == me)
			g_lingo->_globalvars[it._key] = 0;
	}
	g_director->forgetWindow(me);
}

void LM::m_open(int nargs) {
	Window *me = static_cast<Window *>(g_lingo->_state->me.u.obj);
	me->show();
}

void LM::m_maximize(int nargs) {
	Window *me = static_cast<Window *>(g_lingo->_state->me.u.obj);
	me->setMaximized(true);
}

void LM::m_minimize(int nargs) {
	Window *me = static_cast<Window *>(g_lingo->_state->me.u.obj);
	me->ensureMovieIsLoaded();
	me->setMinimized(true);
}

void LM::m_mergeProps(int nargs) {
	Window *me = static_cast<Window *>(g_lingo->_state->me.u.obj);
	if (nargs == 1) {
		WindowOptions::merge(me, g_lingo->pop());
	} else {
		g_lingo->dropStack(nargs);
		g_lingo->lingoError("One parameter expected");
	}

	g_lingo->pushVoid();
}

void LM::m_restore(int nargs) {
	Window *me = static_cast<Window *>(g_lingo->_state->me.u.obj);
	if (me->isMinimized())
		me->setMinimized(false);
	else
		me->setMaximized(false);
}

void LM::m_moveToBack(int nargs) {
	Window *me = static_cast<Window *>(g_lingo->_state->me.u.obj);
	g_lingo->dropStack(nargs);
	// Behind the stage as well
	me->moveToBack();
}

void LM::m_moveToFront(int nargs) {
	Window *me = static_cast<Window *>(g_lingo->_state->me.u.obj);
	me->ensureMovieIsLoaded();

	me->show();
}

// Actor
/*
  collectChangeRects
  getAProp
  hitTest
  ilk
  mouseDown
  mouseHitTest
  mouseTrack
  mouseUp
  setAProp
  stepFrame
  updateRect
*/


} // End of namespace Director

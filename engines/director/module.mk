MODULE := engines/director

MODULE_OBJS = \
	accelerator.o \
	alert.o \
	archive.o \
	archive-save.o \
	cast.o \
	channel.o \
	cursor.o \
	debugger.o \
	director.o \
	events.o \
	fastdraw.o \
	fonts.o \
	frame.o \
	game-quirks.o \
	graphics.o \
	images.o \
	metaengine.o \
	movie.o \
	overview.o \
	picture.o \
	quad.o \
	resource.o \
	rte.o \
	score.o \
	score-recording.o \
	score-saving.o \
	shape-mask.o \
	sound.o \
	sprite.o \
	stxt.o \
	tests.o \
	transitions.o \
	types.o \
	util.o \
	videoworks.o \
	videoworks-window.o \
	window.o \
	castmember/bitmap.o \
	castmember/castmember.o \
	castmember/digitalvideo.o \
	castmember/filmloop.o \
	castmember/movie.o \
	castmember/palette.o \
	castmember/richtext.o \
	castmember/script.o \
	castmember/shape.o \
	castmember/sound.o \
	castmember/text.o \
	castmember/transition.o \
	castmember/xtra.o \
	deskacc/deskacc.o \
	deskacc/eagle.o \
	deskacc/eagle1.o \
	deskacc/eagle2.o \
	deskacc/gustavo.o \
	deskacc/kerry.o \
	deskacc/lesson.o \
	lingo/lingo.o \
	lingo/lingo-builtins.o \
	lingo/lingo-bytecode.o \
	lingo/lingo-code.o \
	lingo/lingo-codegen.o \
	lingo/lingo-events.o \
	lingo/lingo-funcs.o \
	lingo/lingo-gr.o \
	lingo/lingo-image.o \
	lingo/lingo-image-shapes.o \
	lingo/lingo-lex.o \
	lingo/lingo-mci.o \
	lingo/lingo-object.o \
	lingo/lingo-patcher.o \
	lingo/lingo-preprocessor.o \
	lingo/lingo-profiler.o \
	lingo/lingo-the.o \
	lingo/lingo-sound.o \
	lingo/lingo-timeout.o \
	lingo/lingo-values.o \
	lingo/lingodec/ast.o \
	lingo/lingodec/context.o \
	lingo/lingodec/codewritervisitor.o \
	lingo/lingodec/handler.o \
	lingo/lingodec/names.o \
	lingo/lingodec/script.o \
	lingo/xlibs/a/aiff.o \
	lingo/xlibs/a/applecdxobj.o \
	lingo/xlibs/a/askuser.o \
	lingo/xlibs/b/backdrop.o \
	lingo/xlibs/b/barakeobj.o \
	lingo/xlibs/b/batqt.o \
	lingo/xlibs/b/bimxobj.o \
	lingo/xlibs/b/blitpict.o \
	lingo/xlibs/b/blockthedrawingxobj.o \
	lingo/xlibs/c/cdromxobj.o \
	lingo/xlibs/c/closebleedwindowxcmd.o \
	lingo/xlibs/c/colorcursorxobj.o \
	lingo/xlibs/c/colorxobj.o \
	lingo/xlibs/c/commport.o \
	lingo/xlibs/c/consumer.o \
	lingo/xlibs/c/cursorxobj.o \
	lingo/xlibs/d/darkenscreen.o \
	lingo/xlibs/d/dateutil.o \
	lingo/xlibs/d/developerStack.o \
	lingo/xlibs/d/dialogsxobj.o \
	lingo/xlibs/d/dirutil.o \
	lingo/xlibs/d/dolist.o \
	lingo/xlibs/d/dllglue.o \
	lingo/xlibs/d/dpwavi.o \
	lingo/xlibs/d/dpwqtw.o \
	lingo/xlibs/d/draw.o \
	lingo/xlibs/e/ecdctrl.o \
	lingo/xlibs/e/ednox.o \
	lingo/xlibs/e/eventq.o \
	lingo/xlibs/f/fadegammadownxcmd.o \
	lingo/xlibs/f/fadegammaupxcmd.o \
	lingo/xlibs/f/fadegammaxcmd.o \
	lingo/xlibs/f/fedracul.o \
	lingo/xlibs/f/feimasks.o \
	lingo/xlibs/f/feiprefs.o \
	lingo/xlibs/f/fileexists.o \
	lingo/xlibs/f/fileio.o \
	lingo/xlibs/f/findereventsxcmd.o \
	lingo/xlibs/f/findfolder.o \
	lingo/xlibs/f/findsys.o \
	lingo/xlibs/f/findwin.o \
	lingo/xlibs/f/flushmousexfcn.o \
	lingo/xlibs/f/flushxobj.o \
	lingo/xlibs/f/fplayxobj.o \
	lingo/xlibs/f/fsutil.o \
	lingo/xlibs/g/genutils.o \
	lingo/xlibs/g/getpath.o \
	lingo/xlibs/g/getpreffolderpath.o \
	lingo/xlibs/g/getscreenrectsxfcn.o \
	lingo/xlibs/g/getscreensizexfcn.o \
	lingo/xlibs/g/getsoundinlevel.o \
	lingo/xlibs/g/getsoundxfcn.o \
	lingo/xlibs/g/getuinfo.o \
	lingo/xlibs/g/gpid.o \
	lingo/xlibs/h/henry.o \
	lingo/xlibs/h/hitmap.o \
	lingo/xlibs/i/inixobj.o \
	lingo/xlibs/i/instobj.o \
	lingo/xlibs/i/iscd.o \
	lingo/xlibs/i/ispippin.o \
	lingo/xlibs/j/jitdraw3.o \
	lingo/xlibs/j/jwxini.o \
	lingo/xlibs/l/labeldrvxobj.o \
	lingo/xlibs/l/listdev.o \
	lingo/xlibs/m/maniacbg.o \
	lingo/xlibs/m/mapnavigatorxobj.o \
	lingo/xlibs/m/mazexobj.o \
	lingo/xlibs/m/memcheckxobj.o \
	lingo/xlibs/m/memoryxobj.o \
	lingo/xlibs/m/misc.o \
	lingo/xlibs/m/miscx.o \
	lingo/xlibs/m/mmaskxobj.o \
	lingo/xlibs/m/mmovie.o \
	lingo/xlibs/m/moovxobj.o \
	lingo/xlibs/m/movemousejp.o \
	lingo/xlibs/m/movemousexobj.o \
	lingo/xlibs/m/movieidxxobj.o \
	lingo/xlibs/m/movutils.o \
	lingo/xlibs/m/msfile.o \
	lingo/xlibs/m/myfolder.o \
	lingo/xlibs/m/mystisle.o \
	lingo/xlibs/o/openbleedwindowxcmd.o \
	lingo/xlibs/o/orthoplayxobj.o \
	lingo/xlibs/p/paco.o \
	lingo/xlibs/p/palxobj.o \
	lingo/xlibs/p/panel.o \
	lingo/xlibs/p/panomovie.o \
	lingo/xlibs/p/pharaohs.o \
	lingo/xlibs/p/playsoundmoviexobj.o \
	lingo/xlibs/p/popupmenuxobj.o \
	lingo/xlibs/p/porta.o \
	lingo/xlibs/p/prefpath.o \
	lingo/xlibs/p/printomatic.o \
	lingo/xlibs/p/processxobj.o \
	lingo/xlibs/p/putcurs.o \
	lingo/xlibs/q/qtcatmovieplayerxobj.o \
	lingo/xlibs/q/qtmovie.o \
	lingo/xlibs/q/qtsupport.o \
	lingo/xlibs/q/qtversionxfcn.o \
	lingo/xlibs/q/qtvr.o \
	lingo/xlibs/q/quicktime.o \
	lingo/xlibs/r/registercomponent.o \
	lingo/xlibs/r/remixxcmd.o \
	lingo/xlibs/r/runninginforeground.o \
	lingo/xlibs/s/savenrestorexobj.o \
	lingo/xlibs/s/serialportxobj.o \
	lingo/xlibs/s/smallutil.o \
	lingo/xlibs/s/soundjam.o \
	lingo/xlibs/s/spacemgr.o \
	lingo/xlibs/s/stagectl.o \
	lingo/xlibs/s/stagetc.o \
	lingo/xlibs/s/stagetocast.o \
	lingo/xlibs/s/syscolor.o \
	lingo/xlibs/t/temnotaxobj.o \
	lingo/xlibs/t/tengu.o \
	lingo/xlibs/u/unittest.o \
	lingo/xlibs/v/valkyrie.o \
	lingo/xlibs/v/versions.o \
	lingo/xlibs/v/videodiscxobj.o \
	lingo/xlibs/v/vmisonxfcn.o \
	lingo/xlibs/v/vmpresent.o \
	lingo/xlibs/v/volumelist.o \
	lingo/xlibs/v/voyagerxsound.o \
	lingo/xlibs/w/widget.o \
	lingo/xlibs/w/window.o \
	lingo/xlibs/w/wininfo.o \
	lingo/xlibs/w/winxobj.o \
	lingo/xlibs/x/xcmdglue.o \
	lingo/xlibs/x/xio.o \
	lingo/xlibs/x/xplayanim.o \
	lingo/xlibs/x/xplaypacoxfcn.o \
	lingo/xlibs/x/xsoundxfcn.o \
	lingo/xlibs/x/xwin.o \
	lingo/xlibs/y/yasix.o \
	lingo/xtras-cast/animgifxtra.o \
	lingo/xtras-cast/assetxtra.o \
	lingo/xtras-cast/cursorxtra.o \
	lingo/xtras-cast/flashxtra.o \
	lingo/xtras-cast/fontxtra.o \
	lingo/xtras-cast/shockwave3dservices.o \
	lingo/xtras-cast/swaxtra.o \
	lingo/xtras-cast/textformats.o \
	lingo/xtras-cast/textxtra.o \
	lingo/xtras-cast/transitionxtra.o \
	lingo/xtras-cast/vectorshapextra.o \
	lingo/xtras/a/actimectrl.o \
	lingo/xtras/a/actionscriptobjects.o \
	lingo/xtras/a/activex.o \
	lingo/xtras/a/actkey.o \
	lingo/xtras/a/audio.o \
	lingo/xtras/b/border.o \
	lingo/xtras/b/budapi.o \
	lingo/xtras/d/datetime.o \
	lingo/xtras/d/directos.o \
	lingo/xtras/d/directsound.o \
	lingo/xtras/d/displayres.o \
	lingo/xtras/d/dmfade.o \
	lingo/xtras/d/dmpack1.o \
	lingo/xtras/d/dmpack2.o \
	lingo/xtras/d/dmstars.o \
	lingo/xtras/d/dmwaves.o \
	lingo/xtras/d/dmxtremepack.o \
	lingo/xtras/f/fileflex.o \
	lingo/xtras/f/fileio.o \
	lingo/xtras/f/fileutil.o \
	lingo/xtras/f/filextra.o \
	lingo/xtras/f/filextra4.o \
	lingo/xtras/g/getdir.o \
	lingo/xtras/g/glu32.o \
	lingo/xtras/k/keypoll.o \
	lingo/xtras/m/masterapp.o \
	lingo/xtras/m/mbox.o \
	lingo/xtras/m/mui.o \
	lingo/xtras/m/multiuser.o \
	lingo/xtras/n/netlingo.o \
	lingo/xtras/o/openurl.o \
	lingo/xtras/o/oscheck.o \
	lingo/xtras/p/paintx.o \
	lingo/xtras/q/qtvrxtra.o \
	lingo/xtras/r/realmediasupport.o \
	lingo/xtras/r/registryreader.o \
	lingo/xtras/r/resx.o \
	lingo/xtras/r/rtk.o \
	lingo/xtras/s/scrnutil.o \
	lingo/xtras/s/setmouse.o \
	lingo/xtras/s/smacker.o \
	lingo/xtras/s/speechxtra.o \
	lingo/xtras/s/staytoonedball.o \
	lingo/xtras/s/staytoonedglop.o \
	lingo/xtras/s/staytoonedhall.o \
	lingo/xtras/s/staytoonedhigh.o \
	lingo/xtras/s/staytoonedober.o \
	lingo/xtras/s/staytoonedtoon.o \
	lingo/xtras/t/timextra.o \
	lingo/xtras/u/unzipxtra.o \
	lingo/xtras/v/vlist.o \
	lingo/xtras/x/xmlparser.o \
	lingo/xtras/x/xsound.o

# Shockwave 3D needs a renderer. The same condition is in types.h
ifdef USE_TINYGL
MODULE_OBJS += \
	lingo/xtras-cast/shockwave3devents.o \
	lingo/xtras-cast/shockwave3dobject.o \
	lingo/xtras-cast/shockwave3dprops.o \
	lingo/xtras-cast/shockwave3dxtra.o \
	vendor/u3d/CIFXBitStreamX.o \
	vendor/u3d/IFXHistogramDynamic.o \
	w3d/w3d.o \
	w3d/w3dcollision.o \
	w3d/w3dextruder.o \
	w3d/w3dmerge.o \
	w3d/w3dmesh.o \
	w3d/w3dmotion.o \
	w3d/w3dparticles.o \
	w3d/w3dpicking.o \
	w3d/w3drenderer.o \
	w3d/w3drenderer_opengl.o \
	w3d/w3drenderer_tinygl.o \
	w3d/w3dshapes.o \
	w3d/w3dsubdivision.o
else # create_project cannot handle else and ifdef on the same line
ifdef USE_OPENGL_GAME
MODULE_OBJS += \
	lingo/xtras-cast/shockwave3devents.o \
	lingo/xtras-cast/shockwave3dobject.o \
	lingo/xtras-cast/shockwave3dprops.o \
	lingo/xtras-cast/shockwave3dxtra.o \
	vendor/u3d/CIFXBitStreamX.o \
	vendor/u3d/IFXHistogramDynamic.o \
	w3d/w3d.o \
	w3d/w3dcollision.o \
	w3d/w3dextruder.o \
	w3d/w3dmerge.o \
	w3d/w3dmesh.o \
	w3d/w3dmotion.o \
	w3d/w3dparticles.o \
	w3d/w3dpicking.o \
	w3d/w3drenderer.o \
	w3d/w3drenderer_opengl.o \
	w3d/w3drenderer_tinygl.o \
	w3d/w3dshapes.o \
	w3d/w3dsubdivision.o
endif
endif


ifdef USE_IMGUI
MODULE_OBJS += \
	debugger/debugtools.o \
	debugger/dt-cast.o \
	debugger/dt-castdetails.o \
	debugger/dt-controlpanel.o \
	debugger/dt-help.o \
	debugger/dt-lists.o \
	debugger/dt-profiler.o \
	debugger/dt-save-state.o \
	debugger/dt-score.o \
	debugger/dt-script-d2.o \
	debugger/dt-script-d4.o \
	debugger/dt-scripts.o \
	debugger/dt-search.o

endif

# HACK: Skip this when including the file for detection objects.
ifeq "$(LOAD_RULES_MK)" "1"
director-grammar:
	`brew --prefix flex`/bin/flex engines/director/lingo/lingo-lex.l
	`brew --prefix bison`/bin/bison -dv engines/director/lingo/lingo-gr.y
endif

# This module can be built as a plugin
ifeq ($(ENABLE_DIRECTOR), DYNAMIC_PLUGIN)
PLUGIN := 1
endif

# Include common rules
include $(srcdir)/rules.mk

# Detection objects
DETECT_OBJS += $(MODULE)/detection.o

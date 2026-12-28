MODULE := common/formats

MODULE_OBJS := \
	c64_disk_image.o \
	cue.o \
	disk_image.o \
	formatinfo.o \
	iff_container.o \
	ini-file.o \
	json.o \
	markdown.o \
	po_parser.o \
	prodos.o \
	quicktime.o \
	spectrum_tape.o \
	swf.o \
	winexe.o \
	winexe_ne.o \
	winexe_pe.o \
	xfile.o \
	xmlparser.o

# Include common rules
include $(srcdir)/rules.mk

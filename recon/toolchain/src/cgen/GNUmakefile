top_srcdir=..
subdir=cgen

# 
# cross compiling
#
include ../GNUmakefile.cmn
include ../Makefile.sil

PROGRAMS = c168$(EXEEXT)

LIBS =

CPPFLAGS = -I../common -I../hostinc	# host shims, not the target headers
CPPFLAGS += -include sys/types.h -include unistd.h -include stdlib.h -include string.h -include stdarg.h
CFLAGS = $(OPTS) $(WARN)

all: $(PROGRAMS)

include SRCFILES

c168$(EXEEXT): $(C168_OBJS)
	$(AM_V_LD)$(CC) ${CFLAGS} $(C168_OBJS) ${LIBS} $(LDFLAGS) -o $@

install: all
	$(CP) $(PROGRAMS) $(BIN)

install64: all
	$(CP) $(PROGRAMS) ../../bin64

check::

dist::
	$(CP) -a $(SRCS) $(EXTRA_DIST1) $(top_srcdir)/$(DISTDIR2)/$(subdir)
	$(CP) -a $(EXTRA_DIST2) $(top_srcdir)/$(DISTDIR2)/$(subdir)

clean:
	$(RM) *.o *.a $(PROGRAMS)

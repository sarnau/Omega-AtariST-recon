top_srcdir=..
subdir=cpp

include ../GNUmakefile.cmn
include ../Makefile.sil
include SRCFILES

LIBS =

CPPFLAGS = -I../common -I../hostinc	# host shims, not the target headers
CPPFLAGS += -include sys/types.h -include unistd.h -include stdlib.h -include string.h -include stdarg.h -include stdint.h -D__intptr_t=intptr_t
# the target stdlib.h maps these to the host allocator, but that header
# also redefines off_t, so supply the mapping directly instead
CPPFLAGS += -D'lmalloc(n)=malloc(n)' -D'lrealloc(p,n)=realloc(p,n)' -D'lfree(p)=free(p)'
CFLAGS = $(OPTS) $(WARN)

PROGRAMS = cp68$(EXEEXT)

all: $(PROGRAMS)

cp68$(EXEEXT): ${OBJS}
	$(AM_V_LD)${CC} ${CFLAGS} ${OBJS} ${LIBS} $(LDFLAGS) -o $@

install: all
	$(CP) $(PROGRAMS) $(BIN)

install64: all
	$(CP) $(PROGRAMS) ../../bin64

dist::
	$(CP) -a $(SRCS) $(EXTRA_DIST1) $(top_srcdir)/$(DISTDIR2)/$(subdir)
	$(CP) -a $(EXTRA_DIST2) $(top_srcdir)/$(DISTDIR2)/$(subdir)

clean::
	$(RM) *.o $(PROGRAMS)

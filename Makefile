#
# Created by gmakemake (Ubuntu Apr 19 2024) on Wed Dec  2 01:55:43 2026
#

#
# Definitions
#

.SUFFIXES:
.SUFFIXES:	.a .o .c .C .cpp .s .S
.c.o:
		$(COMPILE.c) $<
.C.o:
		$(COMPILE.cc) $<
.cpp.o:
		$(COMPILE.cc) $<
.S.s:
		$(CPP) -o $*.s $<
.s.o:
		$(COMPILE.cc) $<
.c.a:
		$(COMPILE.c) -o $% $<
		$(AR) $(ARFLAGS) $@ $%
		$(RM) $%
.C.a:
		$(COMPILE.cc) -o $% $<
		$(AR) $(ARFLAGS) $@ $%
		$(RM) $%
.cpp.a:
		$(COMPILE.cc) -o $% $<
		$(AR) $(ARFLAGS) $@ $%
		$(RM) $%

CC =		gcc
CXX =		g++

RM = rm -f
AR = ar
LINK.c = $(CC) $(CFLAGS) $(CPPFLAGS) $(LDFLAGS)
LINK.cc = $(CXX) $(CXXFLAGS) $(CPPFLAGS) $(LDFLAGS)
COMPILE.c = $(CC) $(CFLAGS) $(CPPFLAGS) -c
COMPILE.cc = $(CXX) $(CXXFLAGS) $(CPPFLAGS) -c
CPP = $(CPP) $(CPPFLAGS)
########## Default flags (redefine these with a header.mak file if desired)
CXXFLAGS =	-ggdb
CFLAGS =	-ggdb
CLIBFLAGS =	-lm
CCLIBFLAGS =	
########## End of default flags


CPP_FILES =	
C_FILES =	chess.c chess_analyzer.c chess_bot.c chess_perft.c chess_play.c chess_random.c
PS_FILES =	
S_FILES =	
H_FILES =	chess.h
SOURCEFILES =	$(H_FILES) $(CPP_FILES) $(C_FILES) $(S_FILES)
.PRECIOUS:	$(SOURCEFILES)
OBJFILES =	chess.o 

#
# Main targets
#

all:	chess_analyzer chess_bot chess_perft chess_play chess_random 

chess_analyzer:	chess_analyzer.o $(OBJFILES)
	$(CC) $(CFLAGS) -o chess_analyzer chess_analyzer.o $(OBJFILES) $(CLIBFLAGS)

chess_bot:	chess_bot.o $(OBJFILES)
	$(CC) $(CFLAGS) -o chess_bot chess_bot.o $(OBJFILES) $(CLIBFLAGS)

chess_perft:	chess_perft.o $(OBJFILES)
	$(CC) $(CFLAGS) -o chess_perft chess_perft.o $(OBJFILES) $(CLIBFLAGS)

chess_play:	chess_play.o $(OBJFILES)
	$(CC) $(CFLAGS) -o chess_play chess_play.o $(OBJFILES) $(CLIBFLAGS)

chess_random:	chess_random.o $(OBJFILES)
	$(CC) $(CFLAGS) -o chess_random chess_random.o $(OBJFILES) $(CLIBFLAGS)

#
# Dependencies
#

chess.o:	chess.h
chess_analyzer.o:	chess.h
chess_bot.o:	chess.h
chess_perft.o:	chess.h
chess_play.o:	chess.h
chess_random.o:	chess.h

#
# Housekeeping
#

Archive:	archive.tgz

archive.tgz:	$(SOURCEFILES) Makefile
	tar cf - $(SOURCEFILES) Makefile | gzip > archive.tgz

clean:
	-/bin/rm -f $(OBJFILES) chess_analyzer.o chess_bot.o chess_perft.o chess_play.o chess_random.o core

realclean:        clean
	-/bin/rm -f chess_analyzer chess_bot chess_perft chess_play chess_random 

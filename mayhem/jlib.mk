# Builds HPCC's jlib (system/jlib + the sources its CMakeLists links in) as a static archive, using
# the jlib source list from system/jlib/CMakeLists.txt. Upstream's CMake needs the vcpkg tree, so the
# fuzz build compiles the same sources against Debian's -dev packages instead (see mayhem/build.sh).
#   make -f mayhem/jlib.mk OBJDIR=<dir> FLAGS="<compile flags>"
S       := .
OBJDIR  ?= mayhem/build-fuzz
FLAGS   ?=
JWT_INC ?= /opt/toolchains/deps/jwt-cpp-0.7.1/include
CXX     ?= clang++
AR      ?= ar

INC := -Imayhem/include -Isystem/jlib -Isystem/include -Isystem/lzma -Isystem/globalid \
       -Isystem/security/shared -Isystem/security/cryptohelper -Isystem/httplib -Isystem/libbase58 \
       -I$(JWT_INC)
DEFS := -D_LINUX -D_REENTRANT -D_GNU_SOURCE -D_LARGEFILE_SOURCE=1 -D_LARGEFILE64_SOURCE=1 \
        -D_FILE_OFFSET_BITS=64 -D_USE_OPENSSL -D_USE_ZLIB -DCPPHTTPLIB_USE_POLL -D_USRDLL -DJLIB_EXPORTS

JLIB_SRCS := \
  system/jlib/jargv.cpp \
    system/jlib/jarray.cpp \
    system/jlib/javahash.cpp \
    system/jlib/jbsocket.cpp \
    system/jlib/jbuff.cpp \
    system/jlib/jcomp.cpp \
    system/jlib/jconfig.cpp \
    system/jlib/jcontainerized.cpp \
    system/jlib/jcrc.cpp \
    system/jlib/jdebug.cpp \
    system/jlib/jencrypt.cpp \
    system/jlib/jevent.cpp \
    system/jlib/jexcept.cpp \
    system/jlib/jfile.cpp \
    system/jlib/jflz.cpp \
    system/jlib/jhash.cpp \
    system/jlib/jiface.cpp \
    system/jlib/jio.cpp \
    system/jlib/jiouring.cpp \
    system/jlib/jiter.cpp \
    system/jlib/jkeyboard.cpp \
    system/jlib/jlib.cpp \
    system/jlib/jlog.cpp \
    system/jlib/jlz4.cpp \
    system/jlib/jlzbase.cpp \
    system/jlib/jlzma.cpp \
    system/jlib/jlzw.cpp \
    system/jlib/jmd5.cpp \
    system/jlib/jmemleak.cpp \
    system/jlib/jmetrics.cpp \
    system/jlib/jmisc.cpp \
    system/jlib/jmutex.cpp \
    system/jlib/jobserve.cpp \
    system/jlib/jplane.cpp \
    system/jlib/jprop.cpp \
    system/jlib/jptree.cpp \
    system/jlib/jqueue.cpp \
    system/jlib/jregexp.cpp \
    system/jlib/jrowstream.cpp \
    system/jlib/jsecrets.cpp \
    system/jlib/jsem.cpp \
    system/jlib/jset.cpp \
    system/jlib/jsmartsock.cpp \
    system/jlib/jsocket.cpp \
    system/jlib/jsort.cpp \
    system/jlib/jsort2.cpp \
    system/jlib/jstats.cpp \
    system/jlib/jstream.cpp \
    system/jlib/jstring.cpp \
    system/jlib/jprotrace.cpp \
    system/jlib/jsuperhash.cpp \
    system/jlib/jtask.cpp \
    system/jlib/jthread.cpp \
    system/jlib/jtime.cpp \
    system/jlib/junicode.cpp \
    system/jlib/jutil.cpp \
    system/jlib/jtrace.cpp \
    system/jlib/jzstd.cpp \
    system/jlib/jcurl.cpp \
    system/globalid/lnuid.cpp \
    system/codesigner/codesigner.cpp \
    system/codesigner/gpgcodesigner.cpp \
  system/lzma/LzFind.cpp system/lzma/LzmaDec.cpp system/lzma/LzmaEnc.cpp
C_SRCS := system/libbase58/base58.c

OBJS := $(patsubst %.cpp,$(OBJDIR)/%.o,$(JLIB_SRCS)) $(patsubst %.c,$(OBJDIR)/%.o,$(C_SRCS))

# Rebuild every object when the compile flags change (the stamp is only rewritten on a change).
FLAGS_STAMP := $(OBJDIR)/.flags
$(shell mkdir -p $(OBJDIR); echo '$(CXX) $(FLAGS)' | cmp -s - $(FLAGS_STAMP) || echo '$(CXX) $(FLAGS)' > $(FLAGS_STAMP))
$(OBJS): $(FLAGS_STAMP)

$(OBJDIR)/libjlib.a: $(OBJS)
	rm -f $@
	$(AR) rcs $@ $^

$(OBJDIR)/%.o: $(S)/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) -std=c++17 -fPIC $(FLAGS) $(DEFS) $(INC) -MMD -MP -c $< -o $@

$(OBJDIR)/%.o: $(S)/%.c
	@mkdir -p $(dir $@)
	$(CXX) -x c++ -std=c++17 -fPIC $(FLAGS) $(DEFS) $(INC) -MMD -MP -c $< -o $@

-include $(OBJS:.o=.d)

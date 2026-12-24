# Matching build of the Harmattan home app (/usr/bin/meegotouchhome, meegotouchhome-nokia 1.3.3).
#
#   make            compile every unit that has a source into build/base/
#   make target     regenerate build/target/ from the original executable
#   make rescan     the same after a change of tools/manual_names.json or unitfix.json
#   make quick      per-function match report (V=-v lists every function that differs)
#   make app        link build/meegotouchhome (ET_EXEC, same NEEDED)
#   make tool       build meventfeedtool and compare its .text with the original
#   make check-app  compare NEEDED and dynamic symbols with the original
#
# Toolchain: Harmattan Madde CodeSourcery 2009q3 gcc 4.4.1; mgen and mmoc are the original tools.
MADDE    ?= $(HOME)/QtSDK/Madde
TC       ?= $(MADDE)/toolchains/arm-2009q3-67-arm-none-linux-gnueabi-x86_64-unknown-linux-gnu/arm-2009q3-67/bin/arm-none-linux-gnueabi-
SYSROOT  ?= $(MADDE)/sysroots/harmattan_sysroot_10.2011.34-1_slim
QTTOOLS  ?= $(MADDE)/tools/qt-tools_linux_2011-10-07_x86-64_qt4.7.4_mt0.22.12/bin
MOC      ?= $(QTTOOLS)/moc
MMOC     ?= $(QTTOOLS)/mmoc.pl
MGEN     ?= $(QTTOOLS)/mgen
PR13     ?= $(HOME)/MeeGo/meegotouchhome-pr13
BASELIBS ?= $(HOME)/MeeGo/pr13-baselibs
OBJDIFF  ?= $(HOME)/MeeGo/libnokiaswipeextension/objdiff/target/release/objdiff-cli
ORIG     := target/meegotouchhome

.DEFAULT_GOAL := all

CXX      := $(TC)g++
DEFINES  := -D_REENTRANT -DQT_SHARED -DQT_NO_DEBUG -DQT_DBUS_LIB -DQT_SQL_LIB -DQT_XML_LIB -DQT_OPENGL_LIB \
            -DQT_GUI_LIB -DQT_NETWORK_LIB -DQT_CORE_LIB '-DM_APPLICATION_NAME="meegotouchhome"' $(XDEFS)
OPT      ?= -O2 -fno-omit-frame-pointer -fno-strict-overflow
CXXFLAGS := --sysroot=$(SYSROOT) -pipe $(OPT) -g -Wno-psabi -Wall -W $(DEFINES)
Q        := $(SYSROOT)/usr/include/qt4
I        := $(SYSROOT)/usr/include
INCLUDES := -I$(CURDIR)/src -I$(CURDIR)/include -I$(CURDIR)/include/compat \
            -I$(PR13)/src/libmeegotouchhome -I$(PR13)/match/meegotouch \
            -I$(Q) $(foreach m,QtCore QtGui QtDBus QtSql QtXml QtSvg QtOpenGL QtNetwork,-I$(Q)/$(m)) \
            -I$(I)/contextsubscriber -I$(I)/contentaction -I$(I)/qmsystem2 -I$(I)/maemo-meegotouch-interfaces \
            -I$(I)/notificationsystem -I$(I)/duicontrolpanel -I$(I)/dbus-1.0 -I$(SYSROOT)/usr/lib/dbus-1.0/include

# unit -> source: src/<unit>.cpp; gen_<x>data comes from mgen on src/<x>.h
UNITS    := $(shell python3 -c 'import json;print(" ".join(json.load(open("tools/units.json"))))')
HAVE     := $(foreach u,$(filter-out moc_% gen_%,$(UNITS)),$(if $(wildcard src/$(u).cpp),$(u)))
HDRS     := $(wildcard src/*.h include/*.h include/*/*.h)
MOCS     := $(foreach u,$(patsubst moc_%,%,$(filter moc_%,$(UNITS))),$(if $(wildcard src/$(u).h),$(u)))
GENS     := $(foreach u,$(patsubst gen_%data,%,$(filter gen_%,$(UNITS))),$(if $(wildcard src/$(u).h),$(u)))
MMOCS    := $(filter %style %model,$(MOCS))
BASE     := $(HAVE:%=build/base/%.o) $(GENS:%=build/base/gen_%data.o) $(MOCS:%=build/base/moc_%.o)

all: $(BASE)

# "// objdiff-rename: OLD NEW" lines in a source rename gcc-local symbols afterwards.
$(HAVE:%=build/base/%.o): build/base/%.o: src/%.cpp $(HDRS) Makefile
	@mkdir -p build/base
	cd src && $(CXX) -c $(CXXFLAGS) $(INCLUDES) -o $(CURDIR)/$@ $*.cpp
	@python3 tools/rename.py $(TC)objcopy $@ $<
$(MOCS:%=build/base/moc_%.o) $(GENS:%=build/base/gen_%data.o): build/base/%.o: build/moc/%.cpp $(HDRS) Makefile
	@mkdir -p build/base
	$(CXX) -c $(CXXFLAGS) $(INCLUDES) -o $@ $<
$(MOCS:%=build/moc/moc_%.cpp): build/moc/moc_%.cpp: src/%.h tools/mocorder.py
	@mkdir -p build/moc
	cd src && $(if $(filter %style %model,$*),$(MMOC),$(MOC)) $(DEFINES) $*.h -o $(CURDIR)/$@
	@python3 tools/mocorder.py $@
$(GENS:%=build/moc/gen_%data.cpp): build/moc/gen_%data.cpp: src/%.h
	@mkdir -p build/moc
	cd src && $(MGEN) $(if $(filter %style,$*),--style,--model) $*.h $(CURDIR)/build/moc/

target:
	@mkdir -p build
	python3 tools/gen_target.py $(ORIG) tools/units.json build/target > build/target.log
	@! grep -h "'unknown': [1-9]" build/target.log

rescan:
	@mkdir -p build
	python3 tools/funcscan.py $(ORIG) > build/funcscan.log
	python3 tools/mkunits.py > build/mkunits.log
	$(MAKE) --no-print-directory target

# PR1.3 libraries first; libX11 and libmeegotouchviews are added by ld itself, after libc.
HOMELIBS := $(HOME)/MeeGo/home-targets/libmeegotouchhome0_1.3.2-1+0m8_armhf/usr/lib $(HOME)/MeeGo/home-targets/libtimed0/usr/lib
LIBDIRS  := $(HOMELIBS) $(BASELIBS)/usr/lib $(BASELIBS)/lib $(HOME)/MeeGo/multilib-forky/img/usr/lib $(SYSROOT)/usr/lib $(SYSROOT)/lib
LIBS     := -Lbuild/linklibs $(LIBDIRS:%=-Wl,-rpath-link,%) \
            $(shell sed '/libstdc++/,$$d;s/^lib\(.*\)\.so.*/-l\1/' tools/needed.txt)
LDFLAGS  ?= -Wl,--allow-shlib-undefined

build/linklibs/.stamp: tools/linklibs.py tools/needed.txt
	python3 tools/linklibs.py $(LIBDIRS)

# Links only when every source unit exists; LDFLAGS+=-Wl,--unresolved-symbols=ignore-all to try earlier.
app: build/meegotouchhome
build/meegotouchhome: $(BASE) build/linklibs/.stamp
	$(CXX) --sysroot=$(SYSROOT) $(LDFLAGS) -o $@ $(BASE) $(LIBS)

check-app: build/meegotouchhome
	python3 tools/checkexe.py $(ORIG) build/meegotouchhome

quick: all
	python3 tools/quickreport.py $(V)

clean:
	rm -f build/base/*.o build/moc/*.cpp build/meegotouchhome

.PHONY: all tool target rescan quick app check-app clean
.PRECIOUS: build/moc/%.cpp

# The small command line tool of the same package; tools/exetext.py compares the linked .text.
tool: build/meventfeedtool
	-python3 tools/exetext.py target/meventfeedtool build/meventfeedtool 9398
build/meventfeedtool: meventfeedtool/main.cpp Makefile
	@mkdir -p build/linktool
	ln -sf $(firstword $(wildcard $(LIBDIRS:%=%/libmeegotouchevents.so.1))) build/linktool/libmeegotouchevents.so
	ln -sf $(BASELIBS)/usr/lib/libQtDBus.so.4 build/linktool/libQtDBus.so
	ln -sf $(BASELIBS)/usr/lib/libQtGui.so.4 build/linktool/libQtGui.so
	ln -sf $(BASELIBS)/usr/lib/libQtCore.so.4 build/linktool/libQtCore.so
	$(CXX) -c $(CXXFLAGS) $(INCLUDES) -I$(I)/meegotouchevents -o build/meventfeedtool.o $<
	$(CXX) --sysroot=$(SYSROOT) $(LDFLAGS) -o $@ build/meventfeedtool.o -Lbuild/linktool \
	    $(LIBDIRS:%=-Wl,-rpath-link,%) -lmeegotouchevents -lQtDBus -lQtGui -lQtCore -lpthread

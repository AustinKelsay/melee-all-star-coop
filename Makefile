CXXFLAGS ?= -O2 -Wall -Wextra -Wpedantic

.PHONY: rehearse test
rehearse: build/rehearse
	@./build/rehearse

test: build/test-run build/rehearse build/test-panel build/test-score build/test-pair
	@./build/test-pair
	@./build/test-score
	@./build/test-panel
	@./build/test-run
	@sh tests/rehearse.sh
	@PYTHONPATH=tools python3 -m unittest discover -s tests

build/test-run: tests/run.cpp src/run.cpp src/run.hpp | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 -Isrc $(filter %.cpp,$^) -o $@

build:
	mkdir -p $@

build/rehearse: tools/rehearse.cpp src/run.cpp src/run.hpp | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 -Isrc $(filter %.cpp,$^) -o $@

build/test-panel: tests/panel.cpp src/panel.hpp src/run.hpp | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 -Isrc $< -o $@

MELEE_DISC ?= $(CURDIR)/.local/disc.iso
export MELEE_DISC
.PHONY: play practice
play practice:
	@tools/arena/play.sh "$$MELEE_DISC" $(if $(filter practice,$@),--practice)

# Optional Linux integration test. Use the pinned host's real pad structure.
PORT := .local/upstream/port
.PHONY: test-pads
test-pads: | build
	$(CXX) -std=c++17 -UNDEBUG -DMELEE_LINUX -Itools/arena -Isrc \
	    -I$(PORT)/runtime/ppc -I$(PORT)/runtime/host -I$(PORT)/linux/compat \
	    -include $(PORT)/linux/compat/windows.h tests/controllers.cpp \
	    tools/arena/play.cpp src/run.cpp $$(pkg-config --cflags --libs sdl2) -o build/test-pads
	@bwrap --unshare-all --clearenv --ro-bind /usr /usr --symlink usr/lib /lib \
	    --symlink usr/lib /lib64 --dev /dev --proc /proc --tmpfs /work \
	    --ro-bind "$$PWD/build/test-pads" /test --chdir /work --setenv PATH /usr/bin \
	    -- /usr/bin/sh -c 'truncate -s4096 seats && exec /test'

.PHONY: shortcut
shortcut:
	@python3 tools/desktop/install.py

build/test-score: tests/score.cpp src/score.hpp | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 -Isrc $< -o $@

build/test-pair: tests/pair.cpp src/pair.hpp src/panel.hpp src/run.hpp | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 -Isrc $< -o $@

.PHONY: pair pair-practice
pair pair-practice:
	@tools/arena/play.sh "$$MELEE_DISC" --$@

.PHONY: friend-kit
friend-kit:
	@mkdir -p dist
	@python3 -m zipfile -c dist/last-heart-check.zip docs/friend.md tools/arena_friend.py tools/arena_replay.py

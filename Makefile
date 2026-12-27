CXXFLAGS ?= -O2 -Wall -Wextra -Wpedantic
RUN_HEADERS := src/run.hpp src/market.hpp

.PHONY: rehearse test
rehearse: build/rehearse
	@./build/rehearse

build/test-materials: tests/materials.cpp tools/arena/materials.hpp | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 -Itools/arena $< -o $@

test: build/test-materials build/test-home build/test-audio build/test-roguelike build/test-adventure build/test-roster-prompt build/test-results build/test-desktop build/test-matchup build/test-doubles build/test-recap build/test-sky build/test-awards build/test-guide build/test-ground build/test-room-hearts build/test-target-rush build/test-portal build/test-map build/test-finale build/test-teamwork build/test-lineup build/test-sanctuary build/test-rules build/test-setup build/test-challenges build/test-classic build/test-replay-tail build/test-run build/rehearse build/test-panel build/test-score build/test-pair
	@set -e; tmp=$$(mktemp -d); trap 'rmdir "$$tmp"' EXIT; ./build/test-sky "$$tmp"
	@./build/test-adventure
	@./build/test-roguelike
	@./build/test-desktop
	@./build/test-home
	@./build/test-materials
	@./build/test-recap
	@./build/test-awards
	@./build/test-guide
	@./build/test-roster-prompt
	@./build/test-results
	@./build/test-ground
	@./build/test-audio
	@./build/test-room-hearts
	@./build/test-target-rush
	@./build/test-portal
	@./build/test-map
	@./build/test-finale
	@./build/test-matchup
	@./build/test-teamwork
	@./build/test-doubles
	@./build/test-lineup
	@./build/test-sanctuary
	@./build/test-rules
	@./build/test-setup
	@./build/test-challenges
	@./build/test-classic
	@./build/test-replay-tail
	@./build/test-pair
	@./build/test-score
	@./build/test-panel
	@./build/test-run
	@sh tests/rehearse.sh
	@PYTHONPATH=tools python3 -m unittest discover -s tests

build/test-challenges: tests/challenges.cpp src/run.cpp $(RUN_HEADERS) | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 -Isrc $(filter %.cpp,$^) -o $@

build/test-classic: tests/classic.cpp src/run.cpp $(RUN_HEADERS) | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 -Isrc $(filter %.cpp,$^) -o $@

build/test-run: tests/run.cpp src/run.cpp $(RUN_HEADERS) | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 -Isrc $(filter %.cpp,$^) -o $@

build:
	mkdir -p $@

build/rehearse: tools/rehearse.cpp src/run.cpp $(RUN_HEADERS) src/roster.hpp | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 -Isrc $(filter %.cpp,$^) -o $@

build/test-panel: tests/panel.cpp src/panel.hpp $(RUN_HEADERS) | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 -Isrc $< -o $@

MELEE_DISC ?= $(CURDIR)/.local/disc.iso
export MELEE_DISC
.PHONY: play practice
play practice:
	@tools/arena/play.sh "$$MELEE_DISC" $(if $(filter practice,$@),--practice)

.PHONY: routes
routes:
	@printf '%s\n' 'THE LAST HEART   /   Featured routes' '' \
	    'make solo ROUTE=first     7 Easy fights    Stay alive together for a Heart in fight one.' \
	    'make solo ROUTE=boss      7 Easy fights    Teamwork, items and a four-stock Boss Duo.' \
	    'make solo ROUTE=doubles  13 Normal fights  Four Doubles goals, Progressive AI and Encore.' '' \
	    'TRY A NEW ENCOUNTER' \
	    'make solo MODE=adventure ROUTE=boss            Cache or Captain before fight 4.' \
	    'make solo MODE=roguelike ROUTE=boss           Star Forge and bounty before fight 4.' \
	    'make solo MODE=roguelike ROUTE=first SEED=1   Star Forge before fight 2.' '' \
	    'OPTIONAL TRAINED FIGHTERS   /   Check local models with make pro-ai-check' \
	    'make solo ROUTE=first AI=adaptive PARTNER=pro   Falco helps against trained rivals.' \
	    'make classic ROUTE=first AI=pro FIGHT=1         Retry the opener with a friend.' \
	    'With the Plus pack, face Luigi and Sheik in fight 1. Add FIGHT=1 to practice.' \
	    'make solo ROUTE=first SEED=112 AI=adaptive+ PARTNER=pro' \
	    'make classic ROUTE=first SEED=1055 AI=pro+' '' \
	    'Replace solo with classic for couch co-op or native-classic to host. Omit PARTNER=pro.' \
	    'Preview with make route-preview ROUTE=boss. Add SEED=random to reshuffle.' '' \
	    'LOCAL PRACTICE   /   Retry one fight from 0% without career credit' \
	    'make solo ROUTE=first LINEUP=captains FIGHT=3' \
	    'make solo ROUTE=boss FIGHT=final'

# Presets only supply defaults. All five commands use the same Classic settings.
ifdef ROUTE
SEED ?= 33811
ifeq ($(ROUTE),doubles)
AI ?= progressive
LINEUP ?= themed
GOALS ?= doubles
FINALE ?= encore
else
LENGTH ?= 7
DIFFICULTY ?= easy
ifeq ($(ROUTE),boss)
AI ?= vanilla
ITEMS ?= curated
LINEUP ?= themed
GOALS ?= teamwork
FINALE ?= boss
else ifneq ($(ROUTE),first)
$(error Unknown Classic route. Run make routes to see the choices)
endif
endif
endif

ifeq ($(MODE),bossrush)
LENGTH ?= 7
STAGES ?= competitive
LINEUP ?= captains
FINALE ?= boss
MODIFIERS ?= std-all-standard
endif
LENGTH ?= 13
DIFFICULTY ?= normal
STAGES ?= curated
AI ?= competitive
ITEMS ?= off
LINEUP ?= shuffle
GOALS ?= classic
FINALE ?= elite
MODE ?= classic
SPECIAL ?= off
ifneq ($(words $(MODE)),1)
$(error MODE must be classic, adventure, roguelike or bossrush)
endif
ifneq ($(MODE),classic)
ifneq ($(MODE),adventure)
ifneq ($(MODE),roguelike)
ifneq ($(MODE),bossrush)
$(error MODE must be classic, adventure, roguelike or bossrush)
endif
endif
endif
endif
CLASSIC_GOALS = $(GOALS)$(if $(filter-out elite,$(FINALE)),-$(FINALE))
CLASSIC_EXTRAS = $(LINEUP)$(if $(filter-out classic,$(CLASSIC_GOALS)),-$(CLASSIC_GOALS))
CLASSIC_RULES = $(STAGES)-$(AI)-$(ITEMS)$(if $(filter-out shuffle,$(CLASSIC_EXTRAS)),-$(CLASSIC_EXTRAS))
CLASSIC_SETTINGS = $(LENGTH)-$(DIFFICULTY)-$(or $(SEED),random)$(if $(filter-out curated-competitive-off,$(CLASSIC_RULES)),-$(CLASSIC_RULES))
CAMPAIGN_SETTINGS = $(CLASSIC_SETTINGS)
ifneq ($(MODE)-$(SPECIAL)-$(MODIFIERS),classic-off-)
CAMPAIGN_TAIL = $(if $(MODIFIERS),-$(SPECIAL)-$(MODIFIERS),$(if $(filter-out off,$(SPECIAL)),-$(SPECIAL)))
CAMPAIGN_SETTINGS = $(LENGTH)-$(DIFFICULTY)-$(or $(SEED),random)-$(STAGES)-$(AI)-$(ITEMS)-$(LINEUP)-$(GOALS)-$(FINALE)-$(MODE)$(CAMPAIGN_TAIL)
endif
.PHONY: challenge-preview
challenge-preview: build/rehearse
	@settings=$$(python3 tools/native/invite.py "$(CAMPAIGN_SETTINGS)") && ./build/rehearse --challenges "$$settings"

.PHONY: classic native-classic native-original native-classic-original
.PHONY: solo
# Models are local, optional and never downloaded by the game.
.PHONY: pro-ai-setup pro-ai-check pro-ai-plus pro-ai-bosses pro-ai-bosses-plus
pro-ai-setup:
	@PYTHONPATH=tools python3 -m native.pro_ai --runtime "$$ONNX"
pro-ai-check:
	@PYTHONPATH=tools python3 -m native.pro_ai
pro-ai-bosses-plus:
	@if test -n "$$MODELS"; then PYTHONPATH=tools python3 -m native.pro_ai --add-bosses-plus "$$MODELS"; \
	else PYTHONPATH=tools python3 -m native.pro_ai --download-bosses-plus; fi
pro-ai-bosses:
	@if test -n "$$MODELS"; then PYTHONPATH=tools python3 -m native.pro_ai --add-bosses "$$MODELS"; \
	else PYTHONPATH=tools python3 -m native.pro_ai --download-bosses; fi
pro-ai-plus:
	@if test -n "$$MODELS"; then PYTHONPATH=tools python3 -m native.pro_ai --add "$$MODELS"; \
	elif test "$$DOWNLOAD" = 1; then PYTHONPATH=tools python3 -m native.pro_ai --download-plus; \
	else echo "Choose MODELS=/path/to/files for offline setup or DOWNLOAD=1 for the 121 MB download." >&2; exit 2; fi

# Single fights are manual local play only. Reject a typo before opening a room.
ifneq ($(origin FIGHT),undefined)
ifneq ($(MODE),classic)
$(error FIGHT is available only in Classic)
endif
ifneq ($(filter-out solo classic,$(MAKECMDGOALS))$(filter 1,$(PRACTICE)),)
$(error FIGHT is for make solo or make classic without PRACTICE=1)
endif
fight_numbers := 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20 21 22 23 24 25
chosen_fight := $(if $(filter final,$(FIGHT)),$(LENGTH),$(FIGHT))
ifneq ($(words $(FIGHT)):$(filter $(wordlist 1,$(LENGTH),$(fight_numbers)),$(chosen_fight)),1:$(chosen_fight))
$(error Choose FIGHT=final or a number from 1 to $(LENGTH))
endif
endif
SANCTUARY ?= walk
LOCAL_ROOM = SANCTUARY=$(if $(filter walk,$(SANCTUARY)),walk,menu)
PARTNER ?= none
SOLO_SCALING ?= 1v1
ifeq ($(filter $(PARTNER),none cpu pro),)
$(error PARTNER must be none, cpu or pro)
endif
ifeq ($(filter $(SOLO_SCALING),1v1 outnumbered),)
$(error SOLO_SCALING must be 1v1 or outnumbered)
endif
ifeq ($(PARTNER),pro)
ifneq ($(MAKECMDGOALS),solo)
$(error PARTNER=pro is for make solo)
endif
endif
solo:
	@$(LOCAL_ROOM) PARTNER=$(PARTNER) SOLO_SCALING=$(SOLO_SCALING) tools/arena/play.sh "$$MELEE_DISC" --solo "$(CAMPAIGN_SETTINGS)"$(if $(chosen_fight), "$(chosen_fight)")

classic:
	@$(LOCAL_ROOM) tools/arena/play.sh "$$MELEE_DISC" "$(if $(filter 1,$(PRACTICE)),--practice)" "$(CAMPAIGN_SETTINGS)"$(if $(chosen_fight), "$(chosen_fight)")

native-classic: .local/remote-env/.ready
	@PYTHONPATH=tools .local/remote-env/bin/python -m native.play host --classic "$(CAMPAIGN_SETTINGS)" $(if $(filter walk,$(SANCTUARY)),--walk) $(if $(filter 1,$(LAN)),--lan) $(if $(filter 1,$(PRACTICE)),--practice)

.PHONY: launcher signal-local
launcher: .local/remote-env/.ready
	@PYTHONPATH=tools .local/remote-env/bin/python -m launcher

signal-local: .local/remote-env/.ready
	@PYTHONPATH=tools .local/remote-env/bin/python -m launcher.local_signal --port $(or $(PORT),8787)

native-classic-original:
	@cd .local/fallback-2ac9dd1 && $(MAKE) --no-print-directory native-classic

native-original:
	@cd .local/fallback-3d1313f && $(MAKE) --no-print-directory native-host

# Optional Linux integration test. Use the pinned host's real pad structure.
# Disposable careers: First clear + Boss Duo (258), Teamwork + First clear + Encore (131).
PORT := .local/upstream/port
.PHONY: test-pads
ifneq ($(wildcard $(PORT)/runtime/host/host.h),)
test: test-partner test-policy-selection
.PHONY: test-policy-selection
test-policy-selection: build/bench-pro-ai
	@set -e; tmp=$$(mktemp -d); trap 'rm -rf "$$tmp"' EXIT; ./build/bench-pro-ai selection "$$tmp"
ifneq ($(wildcard .local/pro-ai/libonnxruntime.so),)
	@set -e; tmp=$$(mktemp -d); trap 'rm -rf "$$tmp"' EXIT; \
	    cp build/bench-pro-ai "$$tmp/"; ln -s "$$PWD/.local/pro-ai/libonnxruntime.so" "$$tmp/"; \
	    MELEE_PRO_AI_DIR="$$PWD/.local/pro-ai/ProAI" "$$tmp/bench-pro-ai" transition "$$tmp"
endif
endif
.PHONY: test-partner
test-partner: | build
	$(CXX) -std=c++17 -UNDEBUG -DMELEE_LINUX -Itools/arena -Isrc \
	    -I$(PORT)/runtime/ppc -I$(PORT)/runtime/host -I$(PORT)/linux/compat \
	    -include $(PORT)/linux/compat/windows.h tests/partner.cpp -o build/test-partner
	build/test-partner

test-pads: test-partner build/test-canvas | build
	build/test-canvas
	$(CXX) -std=c++17 -UNDEBUG -DMELEE_LINUX -I$(PORT)/runtime/hle \
	    -I$(PORT)/runtime/host -I$(PORT)/linux/compat -include $(PORT)/linux/compat/windows.h \
	    tests/ports.cpp -o build/test-ports
	build/test-ports
	$(CXX) -std=c++17 -UNDEBUG -Itools/arena -Isrc -I$(PORT)/runtime/host tests/team_select.cpp -o build/test-team-select
	build/test-team-select
	$(CXX) -std=c++17 -UNDEBUG -DMELEE_LINUX -Itools/arena -Isrc \
	    -I$(PORT)/runtime/ppc -I$(PORT)/runtime/host -I$(PORT)/linux/compat \
	    -include $(PORT)/linux/compat/windows.h tests/controllers.cpp tests/no_policy.cpp \
	    tools/arena/play.cpp tools/arena/probe.cpp src/run.cpp $$(pkg-config --cflags --libs sdl2) -o build/test-pads
	@bwrap --unshare-all --clearenv --ro-bind /usr /usr --symlink usr/lib /lib \
	    --symlink usr/lib /lib64 --dev /dev --proc /proc --tmpfs /work \
	    --ro-bind "$$PWD/build/test-pads" /test --chdir /work --setenv PATH /usr/bin \
	    -- /usr/bin/sh -ec 'truncate -s4096 seats; /test; \
	        rm seats; truncate -s4096 seats; COOP_WINDOW=1 COOP_CONTINUOUS=1 /test; \
	        rm seats; truncate -s4096 seats; COOP_WINDOW=1 COOP_TEAM_SELECT=1 /test; \
	        rm seats; truncate -s4096 seats; COOP_WINDOW=1 COOP_SOLO=1 /test; \
	        rm seats; truncate -s4096 seats; rc=0; COOP_WINDOW=1 COOP_SOLO=1 COOP_APP_MENU=1 /test || rc=$$?; test $$rc = 87; echo "PASS Solo port 4 Back hold returns only after release"; \
	        rm seats; truncate -s4096 seats; COOP_WINDOW=1 COOP_SOLO=1 COOP_GAME_SELECT=1 /test; \
	        rm seats; truncate -s4096 seats; COOP_WINDOW=1 COOP_SOLO=1 COOP_GAME_SELECT=1 COOP_PRO_AI=1 COOP_PRO_PARTNER=1 /test; \
	        rm seats; truncate -s4096 seats; COOP_WINDOW=1 COOP_SOLO=1 COOP_GAME_SELECT=1 COOP_PRO_AI=1 COOP_PRO_PARTNER=1 COOP_PROBE=duo COOP_CLASSIC=7-easy-33811-chaos-pro /test; \
	        rm seats; truncate -s4096 seats; COOP_WINDOW=1 COOP_SOLO=1 COOP_PROBE=duo COOP_WALK=1 COOP_CLASSIC=7-easy-33811 /test; \
	        rm seats; truncate -s4096 seats; COOP_WINDOW=1 COOP_PROBE=duo COOP_WALK=1 COOP_CLASSIC=7-easy-33811 COOP_TEST_COUCH_GUIDE=1 /test; \
	        rm seats; truncate -s4096 seats; COOP_WINDOW=1 COOP_SOLO=1 COOP_PROBE=duo COOP_CLASSIC=7-easy-33811-curated-competitive-off-shuffle-off-elite-roguelike COOP_TEST_SOLO_ROGUELIKE=1 /test; \
	        rm seats; truncate -s4096 seats; COOP_WINDOW=1 COOP_PROBE=duo COOP_CLASSIC=7-easy-33811-curated-competitive-off-shuffle-off-elite-roguelike COOP_TEST_COUCH_READY=1 /test; \
	        rm seats; truncate -s4096 seats; COOP_WINDOW=1 COOP_SOLO=1 COOP_CLASSIC=7-easy-33811-curated-competitive-off-themed /test; \
	        rm seats; truncate -s4096 seats; COOP_WINDOW=1 COOP_SOLO=1 COOP_CLASSIC=7-easy-33811-curated-competitive-off-themed-classic-boss COOP_TROPHIES=258 COOP_SKY=solo /test; test "$$(cat solo)" = 2; \
	        rm seats; truncate -s4096 seats; COOP_WINDOW=1 COOP_SOLO=1 COOP_PROBE=duo COOP_WALK=1 COOP_CLASSIC=7-easy-33811-curated-competitive-off-themed /test; \
	        rm seats; truncate -s4096 seats; COOP_WINDOW=1 TEST_LOCAL_SETUP=1 TEST_CAMPAIGN_SWITCH=1 /test; \
	        rm seats; truncate -s4096 seats; rc=0; COOP_WINDOW=1 TEST_LOCAL_SETUP=1 TEST_CAMPAIGN_SWITCH=1 COOP_RETURN_RULES=/work/reselect /test || rc=$$?; \
	        test $$rc = 85; grep -q -- "-adventure-mixed:6e 0 20 7 cpu adventure 110$$" reselect; \
	        rm seats; truncate -s4096 seats; rc=0; COOP_WINDOW=1 TEST_LOCAL_SETUP=1 TEST_RETURN_CLASSIC=1 COOP_RETURN_RULES=/work/reselect /test || rc=$$?; \
	        test $$rc = 85; grep -q -- "7-easy-33811-competitive-competitive-off-shuffle-doubles-elite 0 20 7 cpu doubles 103$$" reselect; \
	        rm seats; truncate -s4096 seats; COOP_WINDOW=1 TEST_LOCAL_SETUP=1 TEST_TO_SINGLE=1 /test; \
	        rm seats; truncate -s4096 seats; COOP_WINDOW=1 TEST_LOCAL_SETUP=1 COOP_TROPHIES=131 COOP_SKY=shared /test; test "$$(cat shared)" = 2; \
	        COOP_WINDOW=1 COOP_NATIVE=1 COOP_PAIR=1 COOP_GUEST=1 COOP_TEAM_SELECT=1 /test; \
	        COOP_WINDOW=1 COOP_NATIVE=1 COOP_PAIR=1 COOP_GUEST=1 COOP_TROPHIES=511 COOP_SKY=shared /test'

.PHONY: test-desktop-pads
test-desktop-pads: test-home-pads | build
	$(CXX) -std=c++17 -UNDEBUG -I$(PORT)/linux -I$(PORT)/runtime/abi \
	    tools/desktop/menu.cpp tests/desktop_pad.cpp $$(pkg-config --cflags --libs sdl2 librsvg-2.0) -o build/test-desktop-pads
	@bwrap --unshare-all --clearenv --ro-bind /usr /usr --symlink usr/lib /lib \
	    --symlink usr/lib /lib64 --symlink usr/bin /bin --dev /dev --proc /proc --tmpfs /tmp \
	    --ro-bind /etc/fonts /etc/fonts --setenv PATH /usr/bin --setenv HOME /tmp --setenv SDL_VIDEODRIVER x11 \
	    --ro-bind "$$PWD/build/test-desktop-pads" /test --chdir /tmp \
	    -- /usr/bin/sh -ec 'mkdir -p /tmp/.X11-unix; export SDL_FRAMEBUFFER_ACCELERATION=0; \
	        output=$$(timeout 10 xvfb-run -a -s "-screen 0 1280x720x24 -nolisten tcp -extension GLX" /test); \
	        echo "$$output"; test "$$output" = "$$(printf "released\\nfullscreen classic first grid")"; \
	        output=$$(TEST_CAMPAIGN_INPUT=1 timeout 10 xvfb-run -a -s "-screen 0 1280x720x24 -nolisten tcp -extension GLX" /test); \
	        echo "$$output"; test "$$output" = "$$(printf "released\\nfullscreen classic first grid roguelike")"; \
	        for campaign in adventure roguelike; do \
	            output=$$(TEST_BOSS_CAMPAIGN=$$campaign timeout 10 xvfb-run -a -s "-screen 0 1280x720x24 -nolisten tcp -extension GLX" /test); \
	            echo "$$output"; test "$$output" = "$$(printf "released\\nsolo boss doubles %s" "$$campaign")"; \
	        done; \
	        output=$$(COOP_MENU_LAST="fullscreen classic first doubles adventure" timeout 10 xvfb-run -a -s "-screen 0 1280x720x24 -nolisten tcp -extension GLX" /test); \
	        echo "$$output"; test "$$output" = "$$(printf "released\\nfullscreen classic first doubles roguelike")"'

build/test-desktop: tests/desktop.cpp tools/desktop/menu.hpp | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 -Itools/desktop $< -o $@

build/last-heart-menu: tools/desktop/menu.cpp tools/desktop/input.hpp tools/desktop/menu.hpp $(PORT)/linux/gc_adapter.cpp $(PORT)/linux/gc_adapter.h | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 -pthread -I$(PORT)/linux -I$(PORT)/runtime/abi \
	    $(filter %.cpp,$^) $$(pkg-config --cflags --libs sdl2 librsvg-2.0 libusb-1.0) -o $@

.PHONY: shortcut
shortcut: .local/remote-env/.ready build/last-heart-menu build/last-heart-home
	@python3 tools/desktop/install.py

build/test-score: tests/score.cpp src/score.hpp $(RUN_HEADERS) | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 -Isrc $< -o $@

build/test-pair: tests/pair.cpp src/pair.hpp src/panel.hpp $(RUN_HEADERS) | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 -Isrc $< -o $@

.PHONY: pair pair-practice
pair pair-practice:
	@tools/arena/play.sh "$$MELEE_DISC" --$@

.PHONY: friend-kit
friend-kit:
	@mkdir -p dist
	@cp docs/friend.md dist/START-HERE.txt
	@python3 -m zipfile -c dist/last-heart-check.zip dist/START-HERE.txt tools/arena_friend.py tools/arena_replay.py

# The stock Arena has its own writable install. Never mix online profiles with
# the read-only release mounted by the isolated campaign and test fixtures.
STOCK := .local/online/MeleeUnlocked-1.0.70
.PHONY: arena-online-check arena-online
arena-online-check:
	@python3 tools/arena_friend.py setup "$$MELEE_DISC" --linux .local/arena/linux.tar.gz
	@if [ ! -d "$(STOCK)" ]; then \
		set -eu; mkdir -p .local/online; \
		stage=$$(mktemp -d .local/online/unpack.XXXXXX); \
		tar -xzf .local/arena/linux.tar.gz --no-same-owner -C "$$stage"; \
		mv -T "$$stage/$(notdir $(STOCK))" "$(STOCK)"; rmdir "$$stage"; \
	fi
	@test -x "$(STOCK)/MeleeUnlocked" && test -x "$(STOCK)/melee_source" && \
		test -f "$(STOCK)/melee_game.so" || { echo "Incomplete stock install in $(STOCK)" >&2; exit 1; }
	@echo "Ready to launch stock Arena. This check is offline."

arena-online: arena-online-check
	@echo "Slippi > Direct > Arena. Press Y for Rules. Each add a 20XX bot before choosing Doubles."
	@"$(STOCK)/MeleeUnlocked" --play --iso "$$MELEE_DISC"

# The remote guest only needs the offline page in the ZIP.
.PHONY: remote-kit remote remote-practice
remote-kit:
	@mkdir -p dist
	@python3 -m zipfile -c dist/last-heart-guest.zip tools/remote/guest.html

.local/remote-env/.ready: tools/remote/requirements.txt
	@test -x .local/remote-env/bin/python || uv venv --python 3.11 .local/remote-env
	@uv pip install --python .local/remote-env/bin/python -r $<
	@touch $@

remote remote-practice: remote-kit .local/remote-env/.ready
	@PYTHONPATH=tools .local/remote-env/bin/python -m remote.host $(if $(filter remote-practice,$@),--practice) $(if $(filter 1,$(LAN)),--lan)

.PHONY: native-host native-join native-check native-live-check
native-host native-join: .local/remote-env/.ready
	@PYTHONPATH=tools .local/remote-env/bin/python -m native.play $(@:native-%=%) $(if $(filter 1,$(LAN)),--lan) $(if $(filter 1,$(PRACTICE)),--practice)

native-check: .local/remote-env/.ready
	@tools/remote/regional.sh native
native-live-check: .local/remote-env/.ready
	@tools/remote/regional.sh native-live

.PHONY: native-kit
native-kit:
	@python3 tools/native/kit.py

.PHONY: native-windows-check
native-windows-check: native-kit .local/remote-env/.ready
	@tools/native/check-kit.sh
	@tools/native/cross-check.sh

.PHONY: engine-rooms native-portable windows-host
engine-rooms:
	@COOP_BUILD_OBJECTS=1 bash tools/arena/build.sh
	@if test "$(PLAYTEST_AFTER_BUILD)" != 0; then \
	    if test -x .local/remote-env/bin/python && test -f .local/disc.iso; then \
	        $(MAKE) --no-print-directory playtest PLAYTEST_ARGS="--checks gate"; \
	    else \
	        echo "Private playtests skipped (missing launcher environment or disc). Running offline room tests."; \
	        $(MAKE) --no-print-directory test-classic-room; \
	    fi; \
	fi

windows-host:
	@PATH="$$PWD/.local/env/bin:$$PATH" PYTHONPATH=tools python3 -m native.cross_build

native-portable: windows-host
	@if test -f .local/entities/game/melee_game.so; then python3 tools/arena/engine.py --windows; fi
	@PYTHONPATH=tools python3 -m native.portable
	@PYTHONPATH=tools python3 -m native.check_portable

build/test-replay-tail: tests/replay_tail.cpp tools/arena/replay_tail.hpp tools/arena/probe.hpp | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 -Itools/arena $< -o $@

.PHONY: native-fallback
native-fallback:
	@cd .local/fallback-82aca5b && PYTHONPATH=tools .local/remote-env/bin/python -m native.play host $(if $(filter 1,$(LAN)),--lan) $(if $(filter 1,$(PRACTICE)),--practice)

.PHONY: native-preflight native-report
native-preflight: .local/remote-env/.ready
	@PYTHONPATH=tools .local/remote-env/bin/python -m native.play host --check

native-report:
	@PYTHONPATH=tools python3 -m native.diagnostics $(if $(filter 1,$(GUEST)),join,host)

.PHONY: test-classic-room
test-classic-room: | build
	$(CXX) -std=c++17 -UNDEBUG -DMELEE_LINUX -Itools/arena -Isrc \
	    -I$(PORT)/runtime/ppc -I$(PORT)/runtime/host -I$(PORT)/linux/compat \
	    -I$(PORT)/third_party -I$(PORT)/runtime/hle -include $(PORT)/linux/compat/windows.h tests/classic_room.cpp tests/no_policy.cpp \
	    tools/arena/play.cpp tools/arena/probe.cpp src/run.cpp $$(pkg-config --cflags --libs sdl2) -o build/test-classic-room
	@set -e; for n in 1 3 6; do \
	    COOP_WINDOW=1 COOP_SOLO=1 COOP_PROBE=duo COOP_FIGHT=$$n \
	    COOP_CLASSIC=7-easy-42-curated-competitive-off-shuffle-classic-elite-classic-off-std-bosses-standard-outnumbered \
	        build/test-classic-room 2>build/room-solo-$$n.log || { tail -30 build/room-solo-$$n.log; exit 1; }; \
	    echo "PASS Solo room fight $$n"; \
	done
	@set -e; for spec in 7-hard-1-curated-competitive-off-captains-doubles 13-normal-42 25-hard-1178 7-veryhard-17 7-easy-2 7-normal-1-curated-competitive-off-themed 25-hard-42-home-progressive-curated-themed 13-normal-33811-home-progressive-curated-themed-teamwork 7-easy-42-curated-competitive-off-shuffle-off 7-hard-33811-home-progressive-curated-themed-teamwork-encore 7-hard-33811-home-progressive-curated-themed-teamwork-boss 13-normal-33811-home-progressive-curated-themed-doubles; do \
	    COOP_NATIVE=1 COOP_PAIR=1 COOP_WINDOW=1 COOP_PROBE=duo COOP_CLASSIC=$$spec \
	        build/test-classic-room 2>build/room-$$spec.log || { tail -30 build/room-$$spec.log; exit 1; }; \
	    echo "PASS Classic room $$spec"; \
	done
	@COOP_NATIVE=1 COOP_PAIR=1 COOP_WINDOW=1 COOP_PROBE=duo COOP_CLASSIC=13-normal-33811 \
	    COOP_TEST_REWARD_MISMATCH=1 build/test-classic-room 2>build/room-mismatch.log
	@echo "PASS disputed bonus stops both seats before payout"
	@COOP_NATIVE=1 COOP_PAIR=1 COOP_WINDOW=1 COOP_PROBE=duo COOP_CLASSIC=13-normal-33811-home-progressive-curated-themed-doubles \
	    COOP_TEST_REWARD_MISMATCH=1 build/test-classic-room 2>build/room-credit-mismatch.log
	@echo "PASS disputed Doubles timing stops both seats despite identical reward"

	@set -e; for spec in 7-normal-42-competitive-dynamic+-off-captains-classic-boss-bossrush-off-std-all-standard \
	    7-normal-25-variety-dynamic+-scrambles-captains-classic-elite-classic-mixed:1f \
	    7-normal-8-variety-pro+-off-shuffle-classic-elite-classic-frequent:40-ff0:kb150 \
	    7-easy-33811-curated-competitive-off-shuffle-off-elite-roguelike-off-kb125 \
	    7-normal-33811-chaos-pro-off-shuffle-classic-elite-classic-off-std-off-fast \
	    7-normal-2-variety-pro-off-shuffle-classic-elite-classic-frequent:10-std-all-chill \
	    7-normal-33811-chaos-pro-off-shuffle-classic-elite-classic-frequent:10 \
	    7-normal-8-chaos-pro-off-shuffle-classic-elite-classic-frequent:20 \
	    7-normal-8-variety-pro+-off-shuffle-classic-elite-classic-frequent:40 \
	    7-normal-2-variety-pro-off-shuffle-classic-elite-classic-frequent:10 \
	    13-normal-42-curated-adaptive+-scrambles-captains-classic-boss-classic-mixed \
	    7-hard-3-curated-pro-scrambles-shuffle-doubles-elite-classic-frequent:4 \
	    7-easy-33811-curated-pro-off-shuffle-classic-boss \
	    7-easy-112-curated-adaptive+-off-shuffle-classic-elite \
	    7-easy-1055-curated-pro+-off-shuffle-off-elite-adventure \
	    7-easy-112-curated-adaptive+-off-shuffle-off-elite-roguelike \
	    7-easy-33811-curated-adaptive-off-shuffle-classic-boss \
	    7-easy-33811-curated-adaptive-off-shuffle-off-elite-adventure \
	    7-easy-33811-curated-adaptive-off-shuffle-off-elite-roguelike \
	    7-hard-1-curated-pro-off-captains-doubles 7-hard-1-curated-competitive-off-captains-doubles 13-normal-42 25-hard-1178 7-easy-2 7-easy-33811-curated-vanilla-curated-themed-teamwork-boss 7-hard-33811-home-progressive-curated-themed-doubles-boss 13-normal-33811-home-progressive-curated-themed-doubles; do \
	    case $$spec in *+*) pack=2;; *) pack=1;; esac; \
	    MELEE_PRO_AI_BOSS=1 COOP_PRO_AI=$$pack COOP_WALK=1 COOP_NATIVE=1 COOP_PAIR=1 COOP_WINDOW=1 COOP_PROBE=duo COOP_CLASSIC=$$spec \
	        build/test-classic-room 2>build/walk-$$spec.log || { tail -12 build/walk-$$spec.log; exit 1; }; \
	    echo "PASS paired Sanctuary $$spec"; \
	done
	@set -e; for fault in MISMATCH DROP; do \
	    env COOP_TEST_ROOM_$$fault=1 COOP_WALK=1 COOP_NATIVE=1 COOP_PAIR=1 COOP_WINDOW=1 COOP_PROBE=duo COOP_CLASSIC=13-normal-42 \
	        build/test-classic-room 2>build/walk-$$fault.log || { tail -12 build/walk-$$fault.log; exit 1; }; \
	    echo "PASS portal stops on $$fault"; \
	done

	@set -e; for campaign in adventure roguelike; do \
	    for variant in menu walk tamper; do \
	        options=''; \
	        case "$$variant/$$campaign" in \
	            walk/*) options=COOP_WALK=1 ;; \
	            tamper/adventure) options=COOP_TEST_DECISION_TAMPER=1 ;; \
	            tamper/roguelike) options=COOP_TEST_SHOP_TAMPER=1 ;; \
	        esac; \
	        output=build/room-$$campaign-$$variant.log; \
	        env COOP_NATIVE=1 COOP_PAIR=1 COOP_WINDOW=1 COOP_PROBE=duo $$options \
	            COOP_CLASSIC=7-easy-33811-curated-competitive-off-shuffle-off-elite-$$campaign \
	            build/test-classic-room 2>"$$output" || { tail -20 "$$output"; exit 1; }; \
	        echo "PASS paired $$campaign $$variant"; \
	    done; \
	done
	@PYTHONPATH=tools python3 tests/room_records.py

build/test-setup: tests/setup.cpp src/setup.hpp src/panel.hpp $(RUN_HEADERS) src/run.cpp | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 -Isrc $(filter %.cpp,$^) -o $@

.PHONY: records
records:
	@python3 tools/records.py

build/test-rules: tests/rules.cpp src/run.cpp $(RUN_HEADERS) tools/arena/rules.hpp | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 -Isrc -Itools/arena $(filter %.cpp,$^) -o $@

.PHONY: route-preview
route-preview: build/rehearse
	@settings=$$(python3 tools/native/invite.py "$(CAMPAIGN_SETTINGS)") && ./build/rehearse --route "$$settings"

build/test-sanctuary: tests/sanctuary.cpp src/panel.hpp src/run.cpp $(RUN_HEADERS) | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 -Isrc $(filter %.cpp,$^) -o $@

build/test-lineup: tests/lineup.cpp $(RUN_HEADERS) src/run.cpp src/roster.hpp tools/arena/field_preview.hpp | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 -Isrc -Itools/arena $(filter %.cpp,$^) -o $@

build/test-doubles: tests/doubles.cpp $(RUN_HEADERS) src/run.cpp | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 -UNDEBUG -Isrc $(filter %.cpp,$^) -o $@

build/test-teamwork: tests/teamwork.cpp $(RUN_HEADERS) src/run.cpp | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 -Isrc $(filter %.cpp,$^) -o $@

build/test-map: tests/map.cpp $(RUN_HEADERS) src/run.cpp src/panel.hpp src/pair.hpp | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 -Isrc $(filter %.cpp,$^) -o $@

build/test-finale: tests/finale.cpp $(RUN_HEADERS) src/run.cpp | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 -Isrc $(filter %.cpp,$^) -o $@

.PHONY: test-journey-presets
test-journey-presets: build/rehearse
	@PYTHONPATH=tools python3 tests/presets.py adventure roguelike

.PHONY: test-classic-presets
test-classic-presets: build/rehearse
	@PYTHONPATH=tools python3 tests/presets.py

build/test-target-rush: tests/target_rush.cpp tools/arena/room_objects.hpp src/portal.hpp $(RUN_HEADERS) src/run.cpp | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 -Isrc $(filter %.cpp,$^) -o $@

build/test-portal: tests/portal.cpp tools/arena/room_objects.hpp src/portal.hpp $(RUN_HEADERS) src/run.cpp | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 -Isrc $(filter %.cpp,$^) -o $@

build/test-room-hearts: tests/room_hearts.cpp tools/arena/upgrade_text.hpp tools/arena/rules.hpp tools/arena/goal_text.hpp tools/arena/view.hpp src/room_guide.hpp src/panel.hpp tools/arena/room_audio.hpp tools/arena/rest_hud.hpp tools/arena/replay_tail.hpp tools/arena/exit_prompt.hpp src/portal.hpp $(RUN_HEADERS) src/run.cpp | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 -Isrc -Itools/arena $(filter %.cpp,$^) -o $@

build/test-roster-prompt: tests/roster_prompt.cpp tools/arena/rules_text.hpp tools/arena/roster_prompt.hpp tools/arena/field_preview.hpp tools/arena/view.hpp src/room_guide.hpp src/panel.hpp src/setup.hpp $(RUN_HEADERS) src/run.cpp | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 -UNDEBUG -Isrc -Itools/arena $(filter %.cpp,$^) -o $@

build/test-results: tests/results.cpp tools/arena/campaign_page.hpp tools/arena/fight_label.hpp tools/arena/upgrade_text.hpp tools/arena/market_text.hpp tools/arena/recovery.hpp tools/arena/treatment.hpp tools/arena/roster_prompt.hpp tools/arena/room_objects.hpp tools/desktop/home.hpp tools/desktop/menu.hpp tools/arena/sky.hpp src/roster.hpp src/setup.hpp tools/arena/goal_text.hpp tools/arena/decision_prompt.hpp tools/arena/result_prompt.hpp tools/arena/view.hpp src/room_guide.hpp src/panel.hpp tools/arena/medal_text.hpp src/awards.hpp $(RUN_HEADERS) src/run.cpp | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 -UNDEBUG -Isrc -Itools/arena $(filter %.cpp,$^) -o $@

build/test-ground: tests/ground.cpp tools/arena/ground.hpp | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 -Itools/arena $< -o $@

build/test-guide: tests/guide.cpp src/room_guide.hpp src/panel.hpp $(RUN_HEADERS) | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 -Isrc $< -o $@

build/test-awards: tests/awards.cpp src/awards.hpp $(RUN_HEADERS) src/run.cpp | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 -UNDEBUG -Isrc $(filter %.cpp,$^) -o $@

build/test-sky: tests/sky.cpp tools/arena/sky.hpp src/awards.hpp $(RUN_HEADERS) | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 -UNDEBUG -Itools/arena -Isrc $< -o $@

build/test-recap: tests/recap.cpp tools/arena/treatment.hpp $(RUN_HEADERS) src/run.cpp | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 -UNDEBUG -Isrc -Itools/arena $(filter %.cpp,$^) -o $@

build/test-matchup: tests/matchup.cpp $(RUN_HEADERS) src/run.cpp src/awards.hpp tools/arena/rules.hpp | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 -Isrc -Itools/arena $(filter %.cpp,$^) -o $@

build/test-adventure: tests/adventure.cpp $(RUN_HEADERS) src/run.cpp src/pair.hpp src/panel.hpp | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 -Isrc $(filter %.cpp,$^) -o $@

build/test-roguelike: tests/roguelike.cpp tools/arena/recovery.hpp $(RUN_HEADERS) src/run.cpp src/pair.hpp src/panel.hpp src/portal.hpp tools/arena/rest_hud.hpp | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 -Isrc -Itools/arena $(filter %.cpp,$^) -o $@

IMGUI_DIR := $(PORT)/third_party/imgui
IMGUI_SRC := $(addprefix $(IMGUI_DIR)/,imgui.cpp imgui_draw.cpp imgui_tables.cpp imgui_widgets.cpp)
build/test-canvas: tests/canvas.cpp $(wildcard tools/arena/*.hpp src/*.hpp) src/run.cpp $(IMGUI_SRC) | build
	$(CXX) -std=c++17 -UNDEBUG -Itools/arena -Isrc -I$(IMGUI_DIR) -I$(PORT)/runtime/gx $(filter %.cpp,$^) -o $@

# Keep campaign-only checkouts usable without the pinned Arena host.
ifneq ($(wildcard $(IMGUI_DIR)/imgui.h),)
test: test-hud test-fighter-art
endif
.PHONY: test-hud
test-hud: build/test-hud
	@./build/test-hud

build/test-hud: tests/hud.cpp tests/cues.hpp tools/arena/draw.cpp $(wildcard tools/arena/*.hpp src/*.hpp) src/run.cpp $(IMGUI_SRC) | build
	$(CXX) -std=c++17 -UNDEBUG -DCOOP_HUD_TEST -Itools/arena -Isrc -I$(IMGUI_DIR) -I$(PORT)/runtime/gx -I$(PORT)/runtime/host $(filter %.cpp,$^) -o $@

.PHONY: test-fighter-art
test-fighter-art: build/test-fighter-art
	@./build/test-fighter-art

build/test-fighter-art: tests/fighter_art.cpp tools/arena/fighter_art.hpp $(PORT)/runtime/gx/user_texture.h $(IMGUI_SRC) | build
	$(CXX) -std=c++17 -UNDEBUG -Itools/arena -I$(IMGUI_DIR) -I$(PORT)/runtime/gx $(filter %.cpp,$^) -o $@

build/test-audio: tests/audio.cpp tools/arena/room_audio.hpp | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 -UNDEBUG -Itools/arena $< -o $@

PRO_AI_ORT := $(firstword $(wildcard .local/pro-ai/libonnxruntime.so .local/reference/libonnxruntime.so .local/host/port/linux/full/lib/libonnxruntime.so))

.PHONY: bench-pro-ai
bench-pro-ai: build/bench-pro-ai
	@test -n "$(PRO_AI_ORT)" || { echo "Missing libonnxruntime.so in .local"; exit 1; }
	@ln -sf "$(abspath $(PRO_AI_ORT))" build/libonnxruntime.so
	@./build/bench-pro-ai cold
	@./build/bench-pro-ai race
	@./build/bench-pro-ai exit
	@./build/bench-pro-ai

build/bench-pro-ai: tests/bench_pro_ai.cpp $(PORT)/runtime/hle/phillip_ai.cpp $(PORT)/runtime/hle/phillip_ai.h tools/arena/observation.hpp tools/arena/probe.hpp | build
	$(CXX) -O2 -DNDEBUG -DMELEE_LINUX -std=c++17 -pthread -Itools/arena -Isrc -I$(PORT)/runtime/ppc -I$(PORT)/runtime/hle -I$(PORT)/runtime/abi -I$(PORT)/runtime/host -I$(PORT)/linux/compat -I$(PORT)/third_party -I$(PORT)/third_party/onnxruntime/include $< -ldl -o $@

.PHONY: bench-hud
bench-hud: build/bench-hud
	@./build/bench-hud

build/bench-hud: tests/bench_hud.cpp tests/cues.hpp tools/arena/draw.cpp $(wildcard tools/arena/*.hpp src/*.hpp) src/run.cpp $(IMGUI_SRC) | build
	$(CXX) -O2 -DNDEBUG -std=c++17 -DCOOP_HUD_TEST -Itools/arena -Isrc -I$(IMGUI_DIR) -I$(PORT)/runtime/gx -I$(PORT)/runtime/host $(filter %.cpp,$^) -o $@

.PHONY: guide
guide:
	@python3 tools/build_guide.py

build/test-home: tests/home.cpp tools/desktop/home.hpp tools/desktop/menu.hpp | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 -Itools/desktop $< -o $@

build/last-heart-home: tools/arena/room_audio.hpp tools/desktop/home.cpp tools/desktop/home.hpp tools/desktop/input.hpp tools/desktop/menu.hpp $(PORT)/linux/gc_adapter.cpp $(PORT)/linux/gc_adapter.h | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 -pthread -I$(PORT)/linux -I$(PORT)/runtime/abi \
	    $(filter %.cpp,$^) $$(pkg-config --cflags --libs sdl2 cairo x11 libusb-1.0) -o $@

.PHONY: test-home-window
test-home-window: build/last-heart-home
	@xvfb-run -a -s "-screen 0 1152x648x24 -nolisten tcp" python3 tests/home_window.py

.PHONY: playtest test-mistral-all
playtest: build/last-heart-home
	@.local/remote-env/bin/python -u tools/playtest_suite.py $(PLAYTEST_ARGS)

test-mistral-all: build/last-heart-home
	@.local/remote-env/bin/python -u tools/playtest_suite.py --live --checks all --audit $(PLAYTEST_ARGS)

.PHONY: test-mistral
test-mistral: build/last-heart-home
	@xvfb-run -a -s "-screen 0 1152x648x24 -nolisten tcp" .local/remote-env/bin/python tools/mistral_playtest.py $(PLAYTEST_ARGS)

.PHONY: test-home-pads
test-home-pads: | build
	$(CXX) -std=c++17 -UNDEBUG -I$(PORT)/linux -I$(PORT)/runtime/abi \
	    tools/desktop/home.cpp tests/desktop_pad.cpp $$(pkg-config --cflags --libs sdl2 cairo x11) -o build/test-home-pads
	@bwrap --unshare-all --clearenv --ro-bind /usr /usr --symlink usr/lib /lib \
	    --symlink usr/lib /lib64 --symlink usr/bin /bin --dev /dev --proc /proc --tmpfs /tmp \
	    --ro-bind /etc/fonts /etc/fonts --setenv PATH /usr/bin --setenv HOME /tmp --setenv SDL_VIDEODRIVER x11 \
	    --setenv SDL_FRAMEBUFFER_ACCELERATION 0 --setenv SDL_AUDIODRIVER dummy --setenv TEST_HOME_INPUT 1 \
	    --ro-bind "$$PWD/build/test-home-pads" /test --chdir /tmp \
	    -- /usr/bin/sh -ec 'mkdir -p /tmp/.X11-unix .local/remote-env/bin; \
	        printf "#!/bin/sh\nshift 3\necho \"\$$*\" > /tmp/args\n" > .local/remote-env/bin/python; \
	        chmod +x .local/remote-env/bin/python; \
	        output=$$(timeout 10 xvfb-run -a -s "-screen 0 1280x720x24 -nolisten tcp -extension GLX" /test 0 2 3 5 easy normal hard veryhard); \
	        test "$$output" = "$$(printf "released\nreleased")"; test "$$(cat args)" = "couch allstar 13 normal team"; \
	        echo "PASS quick play on GC port 4 and SDL, release and return"'

.PHONY: test-home-online
test-home-online: build/last-heart-home
	@PYTHONPATH=tools python3 tests/home_online.py

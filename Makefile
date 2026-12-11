CXXFLAGS ?= -O2 -Wall -Wextra -Wpedantic

.PHONY: rehearse test
rehearse: build/rehearse
	@./build/rehearse

test: build/test-run build/rehearse
	@./build/test-run
	@sh tests/rehearse.sh
	@PYTHONPATH=tools python3 -m unittest discover -s tests

build/test-run: tests/run.cpp src/run.cpp src/run.hpp | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 -Isrc $(filter %.cpp,$^) -o $@

build:
	mkdir -p $@

build/rehearse: tools/rehearse.cpp src/run.cpp src/run.hpp | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 -Isrc $(filter %.cpp,$^) -o $@

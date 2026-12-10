# Si no defines RACK_DIR, se busca el Rack SDK en ../Rack-SDK
RACK_DIR ?= ../Rack-SDK

FLAGS +=
CFLAGS +=
CXXFLAGS +=
LDFLAGS +=

SOURCES += $(wildcard src/*.cpp)

DISTRIBUTABLES += $(wildcard res/*.svg) $(wildcard res/knobs/*.svg) $(wildcard res/components/*.svg)
DISTRIBUTABLES += $(wildcard LICENSE*)

include $(RACK_DIR)/plugin.mk

# Prueba del DSP sin abrir Rack: make test
test: tests/test_dsp.cpp src/FunctionGenerator.hpp
	$(CXX) -std=c++11 -O2 -I$(RACK_DIR)/include -I$(RACK_DIR)/dep/include tests/test_dsp.cpp -o tests/test_dsp -lm
	./tests/test_dsp
.PHONY: test

# Prueba del DSP de Metcha Vitra: make test-vitra
test-vitra: tests/test_vitra.cpp src/VitraDSP.hpp
	$(CXX) -std=c++11 -O2 tests/test_vitra.cpp -o tests/test_vitra -lm
	./tests/test_vitra
.PHONY: test-vitra

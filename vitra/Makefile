# Plugin independiente Metcha Vitra.
# Si no defines RACK_DIR, se busca el Rack SDK en ../../Rack-SDK
RACK_DIR ?= ../../Rack-SDK

SOURCES += $(wildcard src/*.cpp)

DISTRIBUTABLES += $(wildcard res/*.svg) $(wildcard res/components/*.svg)
DISTRIBUTABLES += $(wildcard LICENSE*)

include $(RACK_DIR)/plugin.mk

# Prueba del DSP sin abrir Rack: make test
test: tests/test_vitra.cpp src/VitraDSP.hpp
	$(CXX) -std=c++11 -O2 tests/test_vitra.cpp -o tests/test_vitra -lm
	./tests/test_vitra
.PHONY: test

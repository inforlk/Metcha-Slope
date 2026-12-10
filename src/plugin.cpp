#include "plugin.hpp"

Plugin* pluginInstance;

void init(Plugin* p) {
	pluginInstance = p;
	p->addModel(modelMetchaSlope);
	p->addModel(modelMetchaVitra);
}

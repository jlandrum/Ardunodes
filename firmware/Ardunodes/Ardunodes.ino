#include "Config.h"
#include "Shell.h"
Shell shell(deviceScreen());
void setup() { shell.begin(); }
void loop() { shell.tick(); }

#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p build/tests
c++ -std=c++11 -Wall -Wextra -Wno-unused-parameter -Itests/stubs -Ifirmware/Ardunodes \
  tests/settings_calibration.cpp firmware/Ardunodes/Settings.cpp -o build/tests/settings_calibration
build/tests/settings_calibration
c++ -std=c++11 -Wall -Wextra -Wno-unused-parameter -Itests/stubs -Ifirmware/Ardunodes \
  tests/screen_bus.cpp firmware/Ardunodes/Screen.cpp -o build/tests/screen_bus
build/tests/screen_bus
c++ -std=c++11 -Wall -Wextra -Ifirmware/Ardunodes tests/matrix_code.cpp -o build/tests/matrix_code
build/tests/matrix_code
c++ -std=c++11 -Wall -Wextra -Ifirmware/Ardunodes tests/http_parse.cpp -o build/tests/http_parse
build/tests/http_parse
c++ -std=c++11 -Wall -Wextra -Ifirmware/Ardunodes tests/vm.cpp -o build/tests/vm
build/tests/vm

# The following five lines of boilerplate have to be in your project's
# CMakeLists in this exact order for cmake to work correctly
cmake_minimum_required(VERSION 3.16)

# PhiÃªn báº£n firmware (hiá»‡n trÃªn web). TÄƒng khi phÃ¡t hÃ nh, kÃ¨m git tag vX.Y.Z
set(PROJECT_VER "3.0.2")

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(esp32-p5-hub75)

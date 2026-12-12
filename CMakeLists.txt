# The following five lines of boilerplate have to be in your project's
# CMakeLists in this exact order for cmake to work correctly
cmake_minimum_required(VERSION 3.16)

# PhiÃƒÂªn bÃ¡ÂºÂ£n firmware (hiÃ¡Â»â€¡n trÃƒÂªn web). TÃ„Æ’ng khi phÃƒÂ¡t hÃƒÂ nh, kÃƒÂ¨m git tag vX.Y.Z
set(PROJECT_VER "1.3.0-led-text")

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(esp32-p5-hub75)

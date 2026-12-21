#
# Oxygen plugin: IEC104
#
#
cmake_minimum_required(VERSION 3.10)

# Name of the plugin project and compiled plugin file
set(LIBNAME IEC104)

# project name
project(${LIBNAME})

# This is just any stable GUID to help Visual Studio identify the project for rebuilds
set("${LIBNAME}_GUID_CMAKE" "8f8b9f48-282b-4555-8316-6256599d2c91" CACHE INTERNAL "remove this and Visual Studio will mess up incremental builds")

set(CMAKE_CXX_STANDARD 17)

include_directories(
SYSTEM
)

set(SOURCE_FILES
  IEC104.cpp
  IEC104.h
  iec104_logic.h
  iec104_socket.h
)
source_group("Source Files" FILES ${SOURCE_FILES})

add_library(${LIBNAME} SHARED
  ${SOURCE_FILES}
)

target_link_libraries(${LIBNAME}
  odk_framework
)

if(WIN32)
  target_link_libraries(${LIBNAME} ws2_32)
endif()

SetPluginOutputOptions(${LIBNAME})

if(BUILD_TESTING)
  add_plugin_test(IEC104_Server tests/iec104_logic_test.cpp)
endif()

#
# add this to Visual Studio group lib
set_target_properties(${LIBNAME} PROPERTIES FOLDER "odk_plugins")
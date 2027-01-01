# Additional clean files
cmake_minimum_required(VERSION 3.16)

if("${CONFIG}" STREQUAL "" OR "${CONFIG}" STREQUAL "Release")
  file(REMOVE_RECURSE
  "CMakeFiles/batng_box_autogen.dir/AutogenUsed.txt"
  "CMakeFiles/batng_box_autogen.dir/ParseCache.txt"
  "batng_box_autogen"
  )
endif()

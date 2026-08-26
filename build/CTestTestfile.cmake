# CMake generated Testfile for 
# Source directory: /home/giorgia/Hopfield_Network
# Build directory: /home/giorgia/Hopfield_Network/build
# 
# This file includes the relevant testing commands required for 
# testing this directory and lists subdirectories to be tested as well.
if(CTEST_CONFIGURATION_TYPE MATCHES "^([Dd][Ee][Bb][Uu][Gg])$")
  add_test([=[HopfieldNetwork.t]=] "/home/giorgia/Hopfield_Network/build/Debug/HopfieldNetwork.t")
  set_tests_properties([=[HopfieldNetwork.t]=] PROPERTIES  _BACKTRACE_TRIPLES "/home/giorgia/Hopfield_Network/CMakeLists.txt;56;add_test;/home/giorgia/Hopfield_Network/CMakeLists.txt;0;")
elseif(CTEST_CONFIGURATION_TYPE MATCHES "^([Rr][Ee][Ll][Ee][Aa][Ss][Ee])$")
  add_test([=[HopfieldNetwork.t]=] "/home/giorgia/Hopfield_Network/build/Release/HopfieldNetwork.t")
  set_tests_properties([=[HopfieldNetwork.t]=] PROPERTIES  _BACKTRACE_TRIPLES "/home/giorgia/Hopfield_Network/CMakeLists.txt;56;add_test;/home/giorgia/Hopfield_Network/CMakeLists.txt;0;")
elseif(CTEST_CONFIGURATION_TYPE MATCHES "^([Rr][Ee][Ll][Ww][Ii][Tt][Hh][Dd][Ee][Bb][Ii][Nn][Ff][Oo])$")
  add_test([=[HopfieldNetwork.t]=] "/home/giorgia/Hopfield_Network/build/RelWithDebInfo/HopfieldNetwork.t")
  set_tests_properties([=[HopfieldNetwork.t]=] PROPERTIES  _BACKTRACE_TRIPLES "/home/giorgia/Hopfield_Network/CMakeLists.txt;56;add_test;/home/giorgia/Hopfield_Network/CMakeLists.txt;0;")
else()
  add_test([=[HopfieldNetwork.t]=] NOT_AVAILABLE)
endif()

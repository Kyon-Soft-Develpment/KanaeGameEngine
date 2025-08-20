# Distributed under the OSI-approved BSD 3-Clause License.  See accompanying
# file LICENSE.rst or https://cmake.org/licensing for details.

cmake_minimum_required(VERSION ${CMAKE_VERSION}) # this file comes with cmake

# If CMAKE_DISABLE_SOURCE_CHANGES is set to true and the source directory is an
# existing directory in our source tree, calling file(MAKE_DIRECTORY) on it
# would cause a fatal error, even though it would be a no-op.
if(NOT EXISTS "C:/Users/neoda/Documents/KanaeGameEngine/build/_deps/nativefiledialog-src")
  file(MAKE_DIRECTORY "C:/Users/neoda/Documents/KanaeGameEngine/build/_deps/nativefiledialog-src")
endif()
file(MAKE_DIRECTORY
  "C:/Users/neoda/Documents/KanaeGameEngine/build/_deps/nativefiledialog-build"
  "C:/Users/neoda/Documents/KanaeGameEngine/build/_deps/nativefiledialog-subbuild/nativefiledialog-populate-prefix"
  "C:/Users/neoda/Documents/KanaeGameEngine/build/_deps/nativefiledialog-subbuild/nativefiledialog-populate-prefix/tmp"
  "C:/Users/neoda/Documents/KanaeGameEngine/build/_deps/nativefiledialog-subbuild/nativefiledialog-populate-prefix/src/nativefiledialog-populate-stamp"
  "C:/Users/neoda/Documents/KanaeGameEngine/build/_deps/nativefiledialog-subbuild/nativefiledialog-populate-prefix/src"
  "C:/Users/neoda/Documents/KanaeGameEngine/build/_deps/nativefiledialog-subbuild/nativefiledialog-populate-prefix/src/nativefiledialog-populate-stamp"
)

set(configSubDirs Debug)
foreach(subDir IN LISTS configSubDirs)
    file(MAKE_DIRECTORY "C:/Users/neoda/Documents/KanaeGameEngine/build/_deps/nativefiledialog-subbuild/nativefiledialog-populate-prefix/src/nativefiledialog-populate-stamp/${subDir}")
endforeach()
if(cfgdir)
  file(MAKE_DIRECTORY "C:/Users/neoda/Documents/KanaeGameEngine/build/_deps/nativefiledialog-subbuild/nativefiledialog-populate-prefix/src/nativefiledialog-populate-stamp${cfgdir}") # cfgdir has leading slash
endif()

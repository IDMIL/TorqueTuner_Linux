cmake_minimum_required(VERSION 3.25)

project(TorqueTuner_Linux)


set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED True)
# Comment this to false if you do not have a pi3hat RPi Hat for the Moteus Board
set(pi3hat_var ON)
set(timed OFF)
set(DCMAKE_EXPORT_COMPILE_COMMANDS 1)

# Fetches from github the Moteus Board Project for using it's library
include(FetchContent)
fetchcontent_declare(
  moteus
  GIT_REPOSITORY https://github.com/mjbots/moteus.git
  GIT_TAG        ee4f6ac9c6391523876836fcf6f276411b7f3670
)

fetchcontent_makeavailable(moteus)

# Fetches from github the pi3hat Project for using it's library
# the if case is in case you are not using the pi3hat and is instead using the usb can fd adapter.
if(pi3hat_var)
message("Compilling as it should be")
FetchContent_Declare(
  pi3hat
  GIT_REPOSITORY https://github.com/mjbots/pi3hat.git
  GIT_TAG        ef94d30dc1111c2224c7e2de04011033bc8cbd8c
)
# new pihat versions: 6ec60023b7b87a8a6c12b95a351055503315c627 
set(CMAKE_CXX_FLAGS "-mcpu=native -mtune=native")
FetchContent_MakeAvailable(pi3hat)
endif()

# Liblo is used for sending OSC info accross the network when needed. Make sure to install Liblo then
find_package(PkgConfig REQUIRED)
pkg_check_modules(LIBLO REQUIRED liblo)
# pkg_check_modules(LIBMAPPER REQUIRED libmapper)
include_directories(${LIBLO_INCLUDE_DIRS})

# Finds out which system used for setting the audio driver.
if (${CMAKE_SYSTEM_NAME} STREQUAL "Linux")
    if (${CMAKE_SYSTEM_PROCESSOR} MATCHES "arm.*")
        set(COMPUTER "RPI")
    elseif(DEFINED ENV{WSL_DISTRO_NAME})
        set(COMPUTER "WSL")
    else()
        set(COMPUTER "LINUX")
        message(${COMPUTER})
    endif()
endif()

message("${CMAKE_SYSTEM_NAME}")
set(CMAKE_THREAD_PREFER_PTHREAD TRUE)
set(THREADS_PREFER_PTHREAD_FLAG TRUE)


find_package(Threads REQUIRED)
link_libraries(Threads::Threads)

add_compile_definitions(__LITTLE_ENDIAN__)

# using cmake in each library to allow for modularity in code. This permits me to test 
# the Gesture Libray independently from the rest of the project with something that can use OSC for example.
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_subdirectory(lib/Haptic_Gestures_Library)
add_subdirectory(lib/imported_code)

add_library(TorqueTuner src/TorqueTuner.cpp)

target_link_libraries(TorqueTuner moteus::cpp Haptic_Gestures)
target_include_directories(TorqueTuner PUBLIC src/include)

# **************************************************************

add_executable(TT_Linux src/main.cpp src/key_input_class.cpp src/TorqueTuner.cpp src/servo_vector.cpp)
target_link_libraries(TT_Linux moteus::cpp Haptic_Gestures Imported_Code ${LIBLO_LIBRARIES})
if(pi3hat_var)
message("Including the pi3hat Lib")
target_link_libraries(TT_Linux pi3hat::pi3hat)
target_compile_definitions(TT_Linux PUBLIC "pi3hat_var")
endif()
if(timed)
target_compile_definitions(TT_Linux PUBLIC "TIMED")
endif()
target_include_directories(TT_Linux PUBLIC src/include)


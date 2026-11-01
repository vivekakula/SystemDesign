cmake_minimum_required(VERSION 3.16)
project(InterviewDesignDemos LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(CTest)
find_package(Threads REQUIRED)

set(DEMO_NAMES
    twitter
    url_shortener
    video_platform
    ride_sharing
    messaging
    streaming
    parking_lot
    ticket_booking
    food_delivery
    hotel_booking
    library_management
    atm
    splitwise
    elevator
)

foreach(DEMO_NAME IN LISTS DEMO_NAMES)
    add_executable(${DEMO_NAME} ${DEMO_NAME}.cpp)
    target_link_libraries(${DEMO_NAME} PRIVATE Threads::Threads)
    if(MSVC)
        target_compile_options(${DEMO_NAME} PRIVATE /W4 /permissive-)
    else()
        target_compile_options(${DEMO_NAME} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME ${DEMO_NAME} COMMAND ${DEMO_NAME})
endforeach()
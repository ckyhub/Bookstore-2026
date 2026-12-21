cmake_minimum_required(VERSION 3.16)
project(Bookstore LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(code
	src/main.cpp
	src/Program.cpp
	src/Scanner.cpp
	src/LoginStack.cpp
	src/Account.cpp
	src/Library.cpp
	src/Log.cpp
)

target_include_directories(code PRIVATE include)

cmake_minimum_required(VERSION 3.16)

project(jason C)

add_library(jason
	src/json.c
	src/reader.c
)

target_include_directories(jason PUBLIC include src)

target_compile_features(jason PUBLIC c_std_11)

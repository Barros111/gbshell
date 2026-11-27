cmake_minimum_required(VERSION 3.28)
project(gbshell C)

set(CMAKE_C_STANDARD 23)

add_executable(gbshell main.c
        gbtokenize.c
        gbtokenize.h
        gbparse.c
        gbparse.h
)

target_compile_options(gbshell PRIVATE -Wall -Wextra -fanalyzer)
#target_link_options(gbshell PRIVATE -fsanitize=address)
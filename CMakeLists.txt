cmake_minimum_required(VERSION 3.28)
project(gbshell C)

set(CMAKE_C_STANDARD 23)

add_executable(gbshell main.c
        gbtokenize.c
        gbtokenize.h
        gbparse.c
        gbparse.h
        wrappers.c
        wrappers.h
        main.c
        main.c
        main.c
        jobhandler.c
        jobhandler.h
)

target_compile_options(gbshell PRIVATE -Wall -Wextra)
target_compile_definitions(gbshell PRIVATE _GNU_SOURCE)
#target_link_options(gbshell PRIVATE -fsanitize=address)
cmake_minimum_required(VERSION 3.20)

project(sqlite3 LANGUAGES C)

add_library(sqlite3 SHARED
    sqlite3.h
    sqlite3.c)
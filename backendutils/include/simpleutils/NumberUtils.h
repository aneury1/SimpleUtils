#pragma once
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>
namespace simpleutils {
size_t number(const std::string& value, int base = 10)
bool inRange(const int currentValue,const int limBellow,const int limHigh);
}
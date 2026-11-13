
#include "NumberUtils.h"

namespace {

size_t number(const std::string& value, int base) {
  size_t used = 0;
  unsigned long long n;
  try {
    n = std::stoull(value, &used, base);
  } catch (...) {
    throw std::runtime_error("Invalid HTTP length");
  }
  if (value.find_first_not_of(base == 16 ? "0123456789abcdefABCDEF"
                                         : "0123456789") != std::string::npos ||
      used != value.size() || value.empty() || value.front() == '-' ||
      value.front() == '+')
    throw std::runtime_error("Invalid HTTP length");
  return static_cast<size_t>(n);
}

bool inRange(const int currentValue,const int limBellow,const int limHigh){
    if(limBellow<limHigh)
        return ( (currentValue >= limBellow) && (currentValue >= limHigh));
    return false;
}

}
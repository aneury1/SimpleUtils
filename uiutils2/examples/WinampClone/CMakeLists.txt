find_package(CURL REQUIRED)
find_package(OpenSSL REQUIRED)
add_executable(WinampClone main.cpp)
target_link_libraries(WinampClone PRIVATE uiutils::uiutils CURL::libcurl OpenSSL::Crypto)

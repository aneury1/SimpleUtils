find_package(CURL REQUIRED)
find_package(OpenSSL REQUIRED)
add_executable(Wmp11 main.cpp)
target_link_libraries(Wmp11 PRIVATE uiutils::uiutils CURL::libcurl OpenSSL::Crypto)

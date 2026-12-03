// cpprestsdk's thread pool must be joined before OpenSSL's exit handler frees its global state,
// otherwise a pool thread still closing a TLS connection crashes or hangs the process at exit.
#include "FastCommentsClient/api/PublicApi.h"
#include "FastCommentsClient/ApiClient.h"
#include "FastCommentsClient/ApiConfiguration.h"
#include <cstdio>
#include <filesystem>
#include <iterator>
#include <unistd.h>
#include <openssl/crypto.h>

using namespace org::openapitools::client::api;

static bool requestFailed = false;

// Runs inside OPENSSL_cleanup().
static void checkPoolIsJoined() {
    auto threads = std::distance(std::filesystem::directory_iterator("/proc/self/task"),
                                 std::filesystem::directory_iterator{});
    if (threads != 1 || !requestFailed) {
        std::fprintf(stderr, "threads alive during OpenSSL cleanup: %ld, request failed as expected: %d\n",
                     static_cast<long>(threads), requestFailed);
        _exit(1);
    }
}

int main() {
    auto config = std::make_shared<ApiConfiguration>();
    // Nothing listens here: connecting is enough to start the pool and create a TLS context.
    config->setBaseUrl(utility::conversions::to_string_t("https://127.0.0.1:1"));
    PublicApi publicApi(std::make_shared<ApiClient>(config));

    try {
        publicApi.getCommentsPublic(utility::conversions::to_string_t("demo"),
                                    utility::conversions::to_string_t("page")).get();
    } catch (const std::exception&) {
        requestFailed = true;
    }

    OPENSSL_atexit(checkPoolIsJoined);
    return 0;
}

// Sends one report to Bug Catcher from the command line, the C++ take on the PHP README "Try it".
//
//   bugcatcher_desktop_curl <base-url> <project-code> [message] [level]
//   bugcatcher_desktop_curl https://sentinel.vsetkosada.sk tamagoci "hello from C++" 200

#include <bugcatcher/BugCatcher.h>
#include <bugcatcher/curl/CurlHttpTransport.h>

#include <curl/curl.h>

#include <cstdio>
#include <cstdlib>
#include <stdexcept>

int main(int argc, char** argv) {
    if (argc < 3) {
        std::fprintf(stderr, "usage: %s <base-url> <project-code> [message] [level]\n", argv[0]);
        return 2;
    }
    const char* message = argc > 3 ? argv[3] : "bug-catcher-cpp-reporter smoke test";
    const auto level = static_cast<bugcatcher::Level>(argc > 4 ? std::atoi(argv[4]) : 200);

    curl_global_init(CURL_GLOBAL_DEFAULT);
    {
        bugcatcher::CurlHttpTransport transport(argv[1]);
        bugcatcher::StaticReporter<> reporter(transport, argv[2]);
        reporter.setDefaultRequestUri("examples/desktop_curl");

        const bugcatcher::SendResult result = reporter.send(bugcatcher::Report::of(level, message));
        std::printf("HTTP %d -> %s\n", result.httpStatus, result.sent() ? "stored" : "not stored");

        // what an application would do in a catch block
        try {
            throw std::runtime_error("example exception (not sent)");
        } catch (const std::exception& exception) {
            (void)exception;  // reporter.reportException(exception);
        }
        curl_global_cleanup();
        return result.sent() ? 0 : 1;
    }
}

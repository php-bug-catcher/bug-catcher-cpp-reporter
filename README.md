# C++ reporter for [Bug Catcher](https://github.com/php-sentinel/bug-catcher)

The C++ counterpart of [`bug-catcher-curl-reporter`](https://github.com/php-sentinel/bug-catcher-curl-reporter):
sends errors, exceptions and crash backtraces to a Bug Catcher server, from a desktop program or from
an ESP32.

- **Portable core** (C++17, no Arduino, no network code): report model, JSON encoder, `Reporter`.
- **Embedded friendly**: no heap allocation, the JSON is built in a fixed buffer you own; texts are
  cut to the server limits at UTF-8 boundaries; nothing ever throws out of the reporter.
- **Thin adapters**: `ArduinoHttpTransport` (ESP32 `HTTPClient` + `WiFiClientSecure`),
  `CurlHttpTransport` (desktop libcurl), or your own `HttpTransport` in a few lines.
- **Crash reports on ESP32**: `CoreDumpTrace` reads the backtrace ESP-IDF saved to flash on the
  last panic, so it can be reported after the reboot.

## Setup

### PlatformIO

```ini
lib_deps =
    symlink:///path/to/bug-catcher-cpp-reporter   ; a local checkout, or the git URL once published
build_unflags = -std=gnu++11
build_flags = -std=gnu++17
```

The Arduino adapter is compiled only for Arduino ESP32 builds, so the same library also works in a
`native` test environment (the core only).

### CMake

```cmake
add_subdirectory(bug-catcher-cpp-reporter)        # or FetchContent
target_link_libraries(my_app PRIVATE bugcatcher::core)
target_link_libraries(my_app PRIVATE bugcatcher::curl)   # libcurl transport, built when libcurl is found
```

Build and run the tests:

```bash
cmake -S . -B build && cmake --build build && (cd build && ctest --output-on-failure)
```

Options: `BUGCATCHER_BUILD_TESTS`, `BUGCATCHER_BUILD_EXAMPLES` (both on when top level),
`BUGCATCHER_WITH_CURL` (on; skipped with a message when libcurl is missing).

## Try it

Desktop (libcurl):

```cpp
#include <bugcatcher/BugCatcher.h>
#include <bugcatcher/curl/CurlHttpTransport.h>
#include <curl/curl.h>

curl_global_init(CURL_GLOBAL_DEFAULT);
bugcatcher::CurlHttpTransport transport("https://YourBugTrackerInstance.com:8000");
bugcatcher::StaticReporter<> reporter(transport, "projectName");

try {
    throw std::runtime_error("Test exception");
} catch (const std::exception& e) {
    reporter.reportException(e);
}
```

Or run the example: `./build/bugcatcher_desktop_curl https://YourBugTrackerInstance.com projectName "hello" 200`.

ESP32 (see [`examples/esp32`](examples/esp32/src/main.cpp) for the full sketch with the crash report):

```cpp
#include <bugcatcher/BugCatcher.h>
#include <bugcatcher/arduino/ArduinoHttpTransport.h>

bugcatcher::ArduinoHttpTransport transport("https://YourBugTrackerInstance.com", kIsrgRootX1Pem, 5000);
bugcatcher::StaticReporter<4096> reporter(transport, "projectName");   // global: buffer in .bss

void onDownloadFailed(int status) {
    char message[64];
    snprintf(message, sizeof(message), "Content download failed: HTTP %d", status);
    reporter.send(bugcatcher::Report::of(bugcatcher::Level::Error, message).withCode("CONTENT"));
}
```

Your own transport (e.g. to reuse an HTTP client the application already has):

```cpp
class MyTransport final : public bugcatcher::HttpTransport {
public:
    int post(std::string_view path, std::string_view json) override {
        return myHttp.postJson(path, json);   // HTTP status, 0 when there was no response
    }
};
```

## API

| | |
|---|---|
| `Report::of(level, message)` | a report; `.withCode()`, `.withRequestUri()`, `.withTrace()`, `.withProjectCode()` return modified copies. All texts are `string_view`s the caller keeps alive until sent. |
| `Reporter(transport, projectCode, buffer, capacity)` | sends reports; `StaticReporter<N>` owns an `N` byte buffer (default 4096). |
| `send(report)` / `report(level, msg)` / `reportError(msg)` / `reportException(e, level = Critical)` | return a `SendResult` (`sent()`, `status`, `httpStatus`, `traceDropped`). |
| `setDefaultRequestUri(text)` | sent as `requestUri` when a report has none (firmware version, command line...). |
| `Level` | Monolog levels: Debug 100, Info 200, Notice 250, Warning 300, Error 400, Critical 500, Alert 550, Emergency 600. |
| `HttpTransport::post(path, json) -> int` | the only thing a platform has to provide. |
| `CoreDumpTrace` (ESP32) | `load()`, `trace()`, `taskName()`, `programCounter()`, `erase()`. |

`SendStatus`: `Sent` (2xx), `Rejected` (server error, e.g. 404 unknown project, 422 invalid),
`TransportFailed` (no response), `BufferTooSmall`, `NotConfigured` (no project code), `Busy`
(called again from inside the transport; dropped instead of recursing).

## What is sent

`POST {baseUrl}/api/record_logs`, `Content-Type: application/json`, `Accept: application/json`,
answered with `201 Created`:

```json
{"message":"Test exception","level":500,"projectCode":"projectName","requestUri":"","code":"E42"}
```

| field | server rule | reporter |
|---|---|---|
| `message` | required, ≤ 750 characters | cut to 750 bytes at a UTF-8 boundary; an empty message is sent as `(empty message)` |
| `level` | required integer | `Level` number |
| `projectCode` | required, 1–50 characters, must exist (else **404**) | cut to 50 bytes; reports without one are not sent |
| `requestUri` | optional, ≤ 1500 characters | always sent (maybe empty), cut to 1500 bytes |
| `code` | optional, ≤ 15 characters, shown as a chip in the log list | sent only when set, cut to 15 bytes |
| `stackTrace` | only on `/api/record_log_traces` | see below |

Invalid UTF-8 bytes are replaced with `?`, so the body is always valid JSON. Validation errors answer
`422`. The API is public (no authentication) and identifies the project by its code only.

### Stack traces

A report with a trace goes to `POST {baseUrl}/api/record_log_traces` with an extra `stackTrace`
field. Bug Catcher stores and renders exactly one trace format: PHP `serialize()` of a list of
`Kregel\ExceptionProbe\Codeframe` objects. The reporter writes that format itself (a plain string
format, verified byte for byte against PHP), with `file`, `line`, `frame` (function) and an empty
`code` (no sources on the client). The detail page then shows one row per frame.

On an ESP32 the frames are code addresses (`0x400d1234`, line 0); resolve them against the crashed
build with `xtensa-esp32-elf-addr2line -pfiaC -e firmware.elf 0x400d1234 ...`.

At most 32 frames, 200 bytes per file and per function. When a trace does not fit the buffer, the
report is sent without it (`SendResult::traceDropped`).

## Memory and buffer size

The reporter never allocates; the only memory is the request buffer. 2 KB holds any trace-less report
of ordinary text; 4 KB (the `StaticReporter` default) leaves room for a 16 frame core dump trace.
Worst case (every byte of a full message being a control character, escaped as `\u00XX`) needs
about 14 KB; a report that does not fit is not sent (`BufferTooSmall`).

## ESP32 notes

- **Only report while WiFi is up.** `ArduinoHttpTransport` returns 0 immediately when it is not, but
  bringing the link up is the application's job.
- **Short timeout.** The call blocks for up to the transport timeout (default 5 s); the TLS handshake
  alone takes about 1 s and ~40 KB of heap. Report at a point where blocking is fine.
- **Never from an ISR**, a timer callback or a panic handler. Record what happened (a flag, a counter,
  the reset reason, the core dump) and report it later from a normal task, e.g. after the reboot.
- **Pin the CA.** HTTPS always verifies the server; pass the root certificate of the Bug Catcher host
  (ISRG Root X1 for Let's Encrypt). Without one an `https://` request fails rather than going out
  unverified. `http://` URLs (LAN development server) use a plain client.
- **Report each crash once**: call `CoreDumpTrace::erase()` after a successful send.
- **Not thread-safe**: one `Reporter` shares one buffer; use it from one task or guard it.

## License

MIT, see [LICENSE](LICENSE).

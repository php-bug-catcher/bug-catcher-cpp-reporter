// ESP32 example: report the previous crash (core dump) and an application error to Bug Catcher.
//
// Values are the Tamagoči ones; replace the WiFi credentials before flashing.

#include <Arduino.h>
#include <WiFi.h>
#include <esp_system.h>

#include <bugcatcher/BugCatcher.h>
#include <bugcatcher/arduino/ArduinoHttpTransport.h>
#include <bugcatcher/arduino/CoreDumpTrace.h>

namespace {

constexpr char kBugCatcherUrl[] = "https://sentinel.vsetkosada.sk";
constexpr char kProjectCode[] = "tamagoci";

// sentinel.vsetkosada.sk (Let's Encrypt): leaf -> YR2 -> ISRG Root YR, cross-signed by ISRG Root X1.
// ISRG Root X1, valid until 2035-06-04.
constexpr char kIsrgRootX1[] = R"PEM(-----BEGIN CERTIFICATE-----
MIIFazCCA1OgAwIBAgIRAIIQz7DSQONZRGPgu2OCiwAwDQYJKoZIhvcNAQELBQAw
TzELMAkGA1UEBhMCVVMxKTAnBgNVBAoTIEludGVybmV0IFNlY3VyaXR5IFJlc2Vh
cmNoIEdyb3VwMRUwEwYDVQQDEwxJU1JHIFJvb3QgWDEwHhcNMTUwNjA0MTEwNDM4
WhcNMzUwNjA0MTEwNDM4WjBPMQswCQYDVQQGEwJVUzEpMCcGA1UEChMgSW50ZXJu
ZXQgU2VjdXJpdHkgUmVzZWFyY2ggR3JvdXAxFTATBgNVBAMTDElTUkcgUm9vdCBY
MTCCAiIwDQYJKoZIhvcNAQEBBQADggIPADCCAgoCggIBAK3oJHP0FDfzm54rVygc
h77ct984kIxuPOZXoHj3dcKi/vVqbvYATyjb3miGbESTtrFj/RQSa78f0uoxmyF+
0TM8ukj13Xnfs7j/EvEhmkvBioZxaUpmZmyPfjxwv60pIgbz5MDmgK7iS4+3mX6U
A5/TR5d8mUgjU+g4rk8Kb4Mu0UlXjIB0ttov0DiNewNwIRt18jA8+o+u3dpjq+sW
T8KOEUt+zwvo/7V3LvSye0rgTBIlDHCNAymg4VMk7BPZ7hm/ELNKjD+Jo2FR3qyH
B5T0Y3HsLuJvW5iB4YlcNHlsdu87kGJ55tukmi8mxdAQ4Q7e2RCOFvu396j3x+UC
B5iPNgiV5+I3lg02dZ77DnKxHZu8A/lJBdiB3QW0KtZB6awBdpUKD9jf1b0SHzUv
KBds0pjBqAlkd25HN7rOrFleaJ1/ctaJxQZBKT5ZPt0m9STJEadao0xAH0ahmbWn
OlFuhjuefXKnEgV4We0+UXgVCwOPjdAvBbI+e0ocS3MFEvzG6uBQE3xDk3SzynTn
jh8BCNAw1FtxNrQHusEwMFxIt4I7mKZ9YIqioymCzLq9gwQbooMDQaHWBfEbwrbw
qHyGO0aoSCqI3Haadr8faqU9GY/rOPNk3sgrDQoo//fb4hVC1CLQJ13hef4Y53CI
rU7m2Ys6xt0nUW7/vGT1M0NPAgMBAAGjQjBAMA4GA1UdDwEB/wQEAwIBBjAPBgNV
HRMBAf8EBTADAQH/MB0GA1UdDgQWBBR5tFnme7bl5AFzgAiIyBpY9umbbjANBgkq
hkiG9w0BAQsFAAOCAgEAVR9YqbyyqFDQDLHYGmkgJykIrGF1XIpu+ILlaS/V9lZL
ubhzEFnTIZd+50xx+7LSYK05qAvqFyFWhfFQDlnrzuBZ6brJFe+GnY+EgPbk6ZGQ
3BebYhtF8GaV0nxvwuo77x/Py9auJ/GpsMiu/X1+mvoiBOv/2X/qkSsisRcOj/KK
NFtY2PwByVS5uCbMiogziUwthDyC3+6WVwW6LLv3xLfHTjuCvjHIInNzktHCgKQ5
ORAzI4JMPJ+GslWYHb4phowim57iaztXOoJwTdwJx4nLCgdNbOhdjsnvzqvHu7Ur
TkXWStAmzOVyyghqpZXjFaH3pO3JLF+l+/+sKAIuvtd7u+Nxe5AW0wdeRlN8NwdC
jNPElpzVmbUq4JUagEiuTDkHzsxHpFKVK7q4+63SM1N95R1NbdWhscdCb+ZAJzVc
oyi3B43njTOQ5yOf+1CceWxG1bQVs5ZufpsMljq4Ui0/1lvh+wjChP4kqKOJ2qxq
4RgqsahDYVvTH9w7jXbyLeiNdd8XM2w9U/t7y0Ff/9yi0GE44Za4rF2LN9d11TPA
mRGunUHBcnWEvgJBQl9nJEiU0Zsnvgc/ubhPgXRR4Xq37Z0j4r7g1SgEEzwxA57d
emyPxgcYxn/eR44/KJ4EBs+lVDR3veyJm+kXQ99b21/+jh5Xos1AnX5iItreGCc=
-----END CERTIFICATE-----
)PEM";

bugcatcher::ArduinoHttpTransport transport(kBugCatcherUrl, kIsrgRootX1, 5000);
bugcatcher::StaticReporter<4096> reporter(transport, kProjectCode);  // global: the buffer lives in .bss

const char* resetReasonName(esp_reset_reason_t reason) {
    switch (reason) {
        case ESP_RST_PANIC: return "PANIC";
        case ESP_RST_INT_WDT: return "INT_WDT";
        case ESP_RST_TASK_WDT: return "TASK_WDT";
        case ESP_RST_WDT: return "WDT";
        case ESP_RST_BROWNOUT: return "BROWNOUT";
        default: return nullptr;  // power on, deep sleep wake, software restart: nothing to report
    }
}

void reportPreviousCrash() {
    const char* reason = resetReasonName(esp_reset_reason());
    if (reason == nullptr) {
        return;
    }
    char message[96];
#if defined(BUGCATCHER_HAS_CORE_DUMP)
    static bugcatcher::CoreDumpTrace crash;  // static: keeps ~400 bytes off the loop task stack
    if (crash.load()) {
        snprintf(message, sizeof(message), "Crash (%s) in task %s at pc %s", reason, crash.taskName().data(),
                 crash.programCounter().data());
        const auto result = reporter.send(bugcatcher::Report::of(bugcatcher::Level::Critical, message)
                                              .withCode(reason)
                                              .withTrace(crash.trace()));
        if (result.sent()) {
            bugcatcher::CoreDumpTrace::erase();  // report each crash once
        }
        return;
    }
#endif
    snprintf(message, sizeof(message), "Unexpected reset: %s", reason);
    reporter.send(bugcatcher::Report::of(bugcatcher::Level::Critical, message).withCode(reason));
}

}  // namespace

void setup() {
    Serial.begin(115200);
    WiFi.begin("my-ssid", "my-password");
    for (int i = 0; i < 40 && WiFi.status() != WL_CONNECTED; ++i) {
        delay(250);
    }
    if (WiFi.status() != WL_CONNECTED) {
        return;  // reports need a link; ArduinoHttpTransport would return 0 at once anyway
    }

    reporter.setDefaultRequestUri("esp32 example fw 0.1.0");
    reportPreviousCrash();

    const auto result = reporter.send(
        bugcatcher::Report::of(bugcatcher::Level::Info, "bug-catcher-cpp-reporter esp32 example").withCode("EXAMPLE"));
    Serial.printf("Bug Catcher: HTTP %d\n", result.httpStatus);
}

void loop() { delay(1000); }

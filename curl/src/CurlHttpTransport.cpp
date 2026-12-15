#include <bugcatcher/curl/CurlHttpTransport.h>

#include <curl/curl.h>

#include <memory>
#include <utility>

namespace bugcatcher {

namespace {

struct EasyDeleter {
    void operator()(CURL* handle) const noexcept { curl_easy_cleanup(handle); }
};
struct HeaderListDeleter {
    void operator()(curl_slist* list) const noexcept { curl_slist_free_all(list); }
};

/// The response body is of no use to the reporter.
std::size_t discardBody(char*, std::size_t size, std::size_t count, void*) noexcept { return size * count; }

}  // namespace

CurlHttpTransport::CurlHttpTransport(std::string baseUrl, CurlOptions options)
    : baseUrl_(std::move(baseUrl)), options_(std::move(options)) {}

int CurlHttpTransport::post(std::string_view path, std::string_view json) noexcept {
    try {
        const std::unique_ptr<CURL, EasyDeleter> curl(curl_easy_init());
        if (!curl) {
            return 0;
        }
        curl_slist* headers = curl_slist_append(nullptr, "Content-Type: application/json");
        headers = curl_slist_append(headers, "Accept: application/json");
        const std::unique_ptr<curl_slist, HeaderListDeleter> headerList(headers);

        const std::string url = baseUrl_ + std::string(path);
        curl_easy_setopt(curl.get(), CURLOPT_URL, url.c_str());
        curl_easy_setopt(curl.get(), CURLOPT_POST, 1L);
        curl_easy_setopt(curl.get(), CURLOPT_POSTFIELDS, json.data());
        curl_easy_setopt(curl.get(), CURLOPT_POSTFIELDSIZE_LARGE, static_cast<curl_off_t>(json.size()));
        curl_easy_setopt(curl.get(), CURLOPT_HTTPHEADER, headerList.get());
        curl_easy_setopt(curl.get(), CURLOPT_CONNECTTIMEOUT_MS, options_.connectTimeoutMs);
        curl_easy_setopt(curl.get(), CURLOPT_TIMEOUT_MS, options_.timeoutMs);
        curl_easy_setopt(curl.get(), CURLOPT_NOSIGNAL, 1L);
        curl_easy_setopt(curl.get(), CURLOPT_WRITEFUNCTION, discardBody);
        if (!options_.caInfoPath.empty()) {
            curl_easy_setopt(curl.get(), CURLOPT_CAINFO, options_.caInfoPath.c_str());
        }

        if (curl_easy_perform(curl.get()) != CURLE_OK) {
            return 0;
        }
        long status = 0;
        curl_easy_getinfo(curl.get(), CURLINFO_RESPONSE_CODE, &status);
        return static_cast<int>(status);
    } catch (...) {
        return 0;  // std::bad_alloc from the URL string
    }
}

}  // namespace bugcatcher

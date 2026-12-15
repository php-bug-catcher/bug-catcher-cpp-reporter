#pragma once

#include <bugcatcher/HttpTransport.h>

#include <functional>
#include <stdexcept>
#include <string>
#include <vector>

/// Records every request and answers with a preset status (or throws, to test the no-throw promise).
class FakeTransport final : public bugcatcher::HttpTransport {
public:
    struct Request {
        std::string path;
        std::string json;
    };

    explicit FakeTransport(int status = 201) : status_(status) {}

    int post(std::string_view path, std::string_view json) override {
        requests.push_back({std::string(path), std::string(json)});
        if (throws) {
            throw std::runtime_error("transport exploded");
        }
        if (onPost) {
            onPost();
        }
        return status_;
    }

    std::vector<Request> requests;
    bool throws = false;
    std::function<void()> onPost;

private:
    int status_;
};

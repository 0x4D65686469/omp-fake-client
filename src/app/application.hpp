#pragma once

#include "cli/config.hpp"
#include <memory>

namespace ofc {

class Application {
public:
    explicit Application(Config config) noexcept;
    ~Application() noexcept;

    Application(const Application&)            = delete;
    Application& operator=(const Application&) = delete;

    int run() noexcept;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace ofc
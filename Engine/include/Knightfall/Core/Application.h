#pragma once

#include <memory>

namespace kf {

class Application {
public:
    Application();
    ~Application();

    Application(const Application&) = delete;
    Application& operator=(const Application&) = delete;
    Application(Application&&) = delete;
    Application& operator=(Application&&) = delete;

    int Run();

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};

}

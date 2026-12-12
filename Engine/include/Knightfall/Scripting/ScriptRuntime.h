#pragma once

#include <memory>
#include <string>

namespace kf {

class ScriptRuntime {
public:
    ScriptRuntime();
    ~ScriptRuntime();

    ScriptRuntime(const ScriptRuntime&) = delete;
    ScriptRuntime& operator=(const ScriptRuntime&) = delete;
    ScriptRuntime(ScriptRuntime&&) = delete;
    ScriptRuntime& operator=(ScriptRuntime&&) = delete;

    bool IsValid() const;

    bool Execute(const std::string& source, const std::string& name =  "script");

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};
}
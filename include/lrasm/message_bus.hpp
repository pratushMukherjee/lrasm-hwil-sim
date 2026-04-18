#pragma once

#include <any>
#include <functional>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

namespace lrasm {

// Simple in-proc type-erased pub/sub bus. Keyed by channel name.
// Thread-safe: publish and subscribe can be called from multiple threads.
class MessageBus {
  public:
    using Handler = std::function<void(const std::any&)>;
    using Token = std::uint64_t;

    Token subscribe(const std::string& channel, Handler h);
    void unsubscribe(Token token);
    void publish(const std::string& channel, const std::any& msg);

    std::size_t subscriber_count(const std::string& channel) const;

  private:
    struct Sub {
        Token token;
        Handler handler;
    };

    mutable std::mutex mu_;
    std::unordered_map<std::string, std::vector<Sub>> channels_;
    std::uint64_t next_token_{1};
};

} // namespace lrasm

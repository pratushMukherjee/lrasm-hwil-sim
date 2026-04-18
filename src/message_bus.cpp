#include "lrasm/message_bus.hpp"

namespace lrasm {

MessageBus::Token MessageBus::subscribe(const std::string& channel, Handler h) {
    std::lock_guard<std::mutex> lock(mu_);
    const Token tok = next_token_++;
    channels_[channel].push_back({tok, std::move(h)});
    return tok;
}

void MessageBus::unsubscribe(Token token) {
    std::lock_guard<std::mutex> lock(mu_);
    for (auto& kv : channels_) {
        auto& subs = kv.second;
        for (auto it = subs.begin(); it != subs.end(); ++it) {
            if (it->token == token) {
                subs.erase(it);
                return;
            }
        }
    }
}

void MessageBus::publish(const std::string& channel, const std::any& msg) {
    std::vector<Handler> snapshot;
    {
        std::lock_guard<std::mutex> lock(mu_);
        auto it = channels_.find(channel);
        if (it == channels_.end()) return;
        snapshot.reserve(it->second.size());
        for (auto& s : it->second) snapshot.push_back(s.handler);
    }
    for (auto& h : snapshot) h(msg);
}

std::size_t MessageBus::subscriber_count(const std::string& channel) const {
    std::lock_guard<std::mutex> lock(mu_);
    auto it = channels_.find(channel);
    if (it == channels_.end()) return 0;
    return it->second.size();
}

} // namespace lrasm

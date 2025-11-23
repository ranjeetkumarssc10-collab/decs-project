#include "cache.h"

ThreadSafeLRUCache::ThreadSafeLRUCache(size_t capacity) : capacity_(capacity) {}

void ThreadSafeLRUCache::put(const std::string &key, const std::string &value) {
    std::lock_guard<std::mutex> lock(mtx_);
    auto it = items_map_.find(key);
    if (it != items_map_.end()) {
        it->second->second = value;
        items_list_.splice(items_list_.begin(), items_list_, it->second);
        return;
    }
    items_list_.emplace_front(key, value);
    items_map_[key] = items_list_.begin();
    if (items_map_.size() > capacity_) {
        auto last = items_list_.end();
        --last;
        items_map_.erase(last->first);
        items_list_.pop_back();
    }
}

std::optional<std::string> ThreadSafeLRUCache::get(const std::string &key) {
    std::lock_guard<std::mutex> lock(mtx_);
    auto it = items_map_.find(key);
    if (it == items_map_.end()) return std::nullopt;
    items_list_.splice(items_list_.begin(), items_list_, it->second);
    return it->second->second;
}

void ThreadSafeLRUCache::erase(const std::string &key) {
    std::lock_guard<std::mutex> lock(mtx_);
    auto it = items_map_.find(key);
    if (it != items_map_.end()) {
        items_list_.erase(it->second);
        items_map_.erase(it);
    }
}

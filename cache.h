#ifndef CACHE_H
#define CACHE_H

#include <string>
#include <list>
#include <unordered_map>
#include <mutex>
#include <optional>

class ThreadSafeLRUCache {
public:
    ThreadSafeLRUCache(size_t capacity);
    void put(const std::string &key, const std::string &value);
    std::optional<std::string> get(const std::string &key);
    void erase(const std::string &key);

private:
    size_t capacity_;
    std::list<std::pair<std::string, std::string>> items_list_;
    std::unordered_map<std::string, decltype(items_list_.begin())> items_map_;
    std::mutex mtx_;
};

#endif

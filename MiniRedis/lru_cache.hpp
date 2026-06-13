#pragma once
#include <unordered_map>
#include <list>
#include <string>
#include <chrono>
#include <mutex>

struct CacheEntry {
    std::string value;
    // 过期时间点，-1 表示永不过期
    long long expireAt = -1;
};

class LRUCache {
public:
    LRUCache(int capacity = 10000) : capacity(capacity) {}

    // 设置键值，ttl 单位秒，0 表示永不过期
    void set(const std::string& key, const std::string& value, int ttl = 0) {
    std::lock_guard<std::mutex> lock(mtx);

    long long expireAt = -1;
    if (ttl > 0) {
        expireAt = now() + ttl;
    }

    auto it = cacheMap.find(key);
    if (it != cacheMap.end()) {
        // 已存在，更新值并移到链表头
        it->second->second.value = value;
        it->second->second.expireAt = expireAt;
        cacheList.splice(cacheList.begin(), cacheList, it->second);
        return;
    }

    // 超出容量，淘汰链表尾部
    if ((int)cacheList.size() >= capacity) {
        auto last = cacheList.back();
        cacheMap.erase(last.first);
        cacheList.pop_back();
    }

    cacheList.push_front({key, {value, expireAt}});
    cacheMap[key] = cacheList.begin();
}

    // 获取键值，返回 "" 表示不存在或已过期
    std::string get(const std::string& key) {
        std::lock_guard<std::mutex> lock(mtx);

        auto it = cacheMap.find(key);
        if (it == cacheMap.end()) return "";

        // 检查是否过期（懒删除）
        if (isExpired(it->second->second)) {
            cacheList.erase(it->second);
            cacheMap.erase(it);
            return "";
        }

        // 移到链表头（最近使用）
        cacheList.splice(cacheList.begin(), cacheList, it->second);
        return it->second->second.value;
    }

    // 删除键
    bool del(const std::string& key) {
        std::lock_guard<std::mutex> lock(mtx);
        auto it = cacheMap.find(key);
        if (it == cacheMap.end()) return false;
        cacheList.erase(it->second);
        cacheMap.erase(it);
        return true;
    }

    // 设置过期时间
    bool expire(const std::string& key, int ttl) {
        std::lock_guard<std::mutex> lock(mtx);
        auto it = cacheMap.find(key);
        if (it == cacheMap.end()) return false;
        it->second->second.expireAt = now() + ttl;
        return true;
    }

    // 查询剩余过期时间
    long long ttl(const std::string& key) {
        std::lock_guard<std::mutex> lock(mtx);
        auto it = cacheMap.find(key);
        if (it == cacheMap.end()) return -2; // 键不存在
        if (it->second->second.expireAt == -1) return -1; // 永不过期
        long long remain = it->second->second.expireAt - now();
        if (remain <= 0) {
            cacheList.erase(it->second);
            cacheMap.erase(it);
            return -2;
        }
        return remain;
    }

    // 获取所有键（用于持久化）
    std::list<std::pair<std::string, CacheEntry>> getAll() {
        std::lock_guard<std::mutex> lock(mtx);
        return cacheList;
    }

    int size() {
    std::lock_guard<std::mutex> lock(mtx);
    return (int)cacheList.size();
    }

private:
    long long now() {
        return std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::system_clock::now().time_since_epoch()
        ).count();
    }

    bool isExpired(const CacheEntry& entry) {
        if (entry.expireAt == -1) return false;
        return now() >= entry.expireAt;
    }

    int capacity;
    std::list<std::pair<std::string, CacheEntry>> cacheList;
    std::unordered_map<std::string, std::list<std::pair<std::string, CacheEntry>>::iterator> cacheMap;
    std::mutex mtx;
};
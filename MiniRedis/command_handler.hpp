#pragma once
#include "lru_cache.hpp"
#include <string>
#include <vector>
#include <sstream>
#include <fstream>

class CommandHandler {
public:
    CommandHandler(LRUCache& cache) : cache(cache) {}

    // 解析并执行命令，返回结果字符串
    std::string handle(const std::string& input) {
        std::vector<std::string> tokens = parse(input);
        if (tokens.empty()) return "-ERR empty command\r\n";

        std::string cmd = tokens[0];
        // 转大写
        for (auto& c : cmd) c = toupper(c);

        if (cmd == "SET") {
            if (tokens.size() < 3) return "-ERR wrong number of arguments\r\n";
            int ttl = 0;
            if (tokens.size() >= 5 && toupper(tokens[3][0]) == 'E') {
                ttl = std::stoi(tokens[4]);
            }
            cache.set(tokens[1], tokens[2], ttl);
            return "+OK\r\n";

        } else if (cmd == "GET") {
            if (tokens.size() < 2) return "-ERR wrong number of arguments\r\n";
            std::string val = cache.get(tokens[1]);
            if (val.empty()) return "$-1\r\n"; // nil
            return "$" + std::to_string(val.size()) + "\r\n" + val + "\r\n";

        } else if (cmd == "DEL") {
            if (tokens.size() < 2) return "-ERR wrong number of arguments\r\n";
            bool ok = cache.del(tokens[1]);
            return ok ? ":1\r\n" : ":0\r\n";

        } else if (cmd == "EXPIRE") {
            if (tokens.size() < 3) return "-ERR wrong number of arguments\r\n";
            bool ok = cache.expire(tokens[1], std::stoi(tokens[2]));
            return ok ? ":1\r\n" : ":0\r\n";

        } else if (cmd == "TTL") {
            if (tokens.size() < 2) return "-ERR wrong number of arguments\r\n";
            long long t = cache.ttl(tokens[1]);
            return ":" + std::to_string(t) + "\r\n";

        } else if (cmd == "DBSIZE") {
            return ":" + std::to_string(cache.size()) + "\r\n";

        } else if (cmd == "SAVE") {
            return save() ? "+OK\r\n" : "-ERR save failed\r\n";

        } else if (cmd == "PING") {
            return "+PONG\r\n";

        } else {
            return "-ERR unknown command '" + tokens[0] + "'\r\n";
        }
    }

    // 持久化到文件
    bool save(const std::string& filename = "dump.rdb") {
        std::ofstream file(filename);
        if (!file.is_open()) return false;
        for (auto& [key, entry] : cache.getAll()) {
            file << key << " " << entry.value << " " << entry.expireAt << "\n";
        }
        return true;
    }

    // 从文件加载
    bool load(const std::string& filename = "dump.rdb") {
        std::ifstream file(filename);
        if (!file.is_open()) return false;
        std::string key, value;
        long long expireAt;
        while (file >> key >> value >> expireAt) {
            CacheEntry entry{value, expireAt};
            cache.set(key, value);
            if (expireAt != -1) {
                long long remain = expireAt - std::chrono::duration_cast<std::chrono::seconds>(
                    std::chrono::system_clock::now().time_since_epoch()).count();
                if (remain > 0) cache.expire(key, remain);
                else cache.del(key);
            }
        }
        return true;
    }

private:
    std::vector<std::string> parse(const std::string& input) {
        std::vector<std::string> tokens;
        std::istringstream iss(input);
        std::string token;
        while (iss >> token) tokens.push_back(token);
        return tokens;
    }

    LRUCache& cache;
};
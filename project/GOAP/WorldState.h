#pragma once
#include <string>
#include <unordered_map>

using WorldState = std::unordered_map<std::string, bool>;

struct WorldStateHash
{
    size_t operator()(const WorldState& state) const
    {
        size_t hash = 0;
        for (const auto& [key, value] : state)
        {
            hash ^= std::hash<std::string>()(key) ^ std::hash<bool>()(value);
        }
        return hash;
    }
};

struct WorldStateEqual
{
    bool operator()(const WorldState& a, const WorldState& b) const
    {
        return a == b;
    }
};
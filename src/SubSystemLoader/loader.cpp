#include <nlohmann/json.hpp>
#include <fstream>
#include <vector>
#include <string>
#include <stdexcept>
#include "loader.hpp"

using json = nlohmann::json;
using ParameterValues = std::unordered_map<std::string, double>;

struct Subsystem loadSubsystemFromJson(const std::string &jsonString)
{
    json j = json::parse(jsonString);

    Subsystem subsystem;
    subsystem.name = j["name"].get<std::string>();
    subsystem.apid = j["apid"].get<int>();

    if (subsystem.apid <= 0 || subsystem.apid >= 2048)
        throw std::runtime_error("Bad apid for " + subsystem.name + "(" + std::to_string(subsystem.apid) + ")");

    for (const auto &param : j["parameters"])
    {
        Parameter parameter;
        parameter.name = param["name"].get<std::string>();
        parameter.unit = param["unit"].get<std::string>();
        parameter.type = param["type"].get<std::string>();
        parameter.scale = param["scale"].get<double>();

        subsystem.parameters.push_back(parameter);
    }

    return subsystem;
}

std::vector<Subsystem> loadSubsystemsFromJsonFile(const std::string &filePath)
{
    std::ifstream file(filePath);
    if (!file.is_open())
    {
        throw std::runtime_error("Could not open file: " + filePath);
    }

    json root = json::parse(file);
    std::vector<Subsystem> subsystems;

    for (const auto &subsystem : root["subsystems"])
    {
        subsystems.push_back(loadSubsystemFromJson(subsystem.dump()));
    }

    return subsystems;
}

const ParameterValues *getParametersByApid(uint16_t apid)
{
    static const auto apidCache = [&]()
    {
        const std::string filePath = SYSTEM_JSON_PATH;
        std::ifstream file(filePath);
        if (!file.is_open())
        {
            throw std::runtime_error("Could not open JSON file: " + filePath);
        }

        json data = json::parse(file);
        std::unordered_map<uint16_t, ParameterValues> cache;

        for (const auto &sub : data.at("subsystems"))
        {
            uint16_t subApid = sub.at("apid").get<uint16_t>();
            ParameterValues params;

            for (const auto &p : sub.at("parameters"))
            {
                std::string paramName = p.at("name").get<std::string>();

                double val = p.contains("value") ? p.at("value").get<double>() : 0.0;
                params.emplace(std::move(paramName), val);
            }

            cache.emplace(subApid, std::move(params));
        }

        return cache;
    }(); // called immediatelly

    auto it = apidCache.find(apid);
    if (it == apidCache.end())
    {
        return NULL;
    }

    return &it->second;
}

const Subsystem *getSubsystemByApid(uint16_t apid)
{
    static const std::vector<Subsystem> subsystems = loadSubsystemsFromJsonFile(SYSTEM_JSON_PATH);

    for (const Subsystem &subsystem : subsystems)
    {
        if (subsystem.apid == apid)
            return &subsystem;
    }
    return nullptr;
}

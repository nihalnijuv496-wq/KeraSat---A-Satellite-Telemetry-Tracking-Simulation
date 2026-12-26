#include <nlohmann/json.hpp>
#include <fstream>
#include <vector>

using json = nlohmann::json;

struct Parameter
{
    std::string name;
    std::string unit;
    std::string type;
    double scale;
};

struct Subsystem
{
    std::string name;
    int apid;
    std::vector<Parameter> parameters;
};

struct Subsystem loadSubsystemFromJson(const std::string &jsonString)
{
    json j = json::parse(jsonString);

    Subsystem subsystem;
    subsystem.name = j["name"].get<std::string>();
    subsystem.apid = j["apid"].get<int>();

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
        subsystems.push_back(loadSubsystemFromJson(subsystem));
    }

    return subsystems;
}

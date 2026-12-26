#pragma once

#include <string>
#include <vector>

struct Parameter
{
    std::string name;
    std::string unit;
    std::string type;
    double scale = 1.0;
};

struct Subsystem
{
    std::string name;
    int apid = 0;
    std::vector<Parameter> parameters;
};

struct Subsystem loadSubsystemFromJson(const std::string &jsonString);

std::vector<Subsystem> loadSubsystemsFromJsonFile(const std::string &filePath);
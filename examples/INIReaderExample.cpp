// Example that shows simple usage of the INIReader class

#include <cassert>
#include <iostream>
#include "../cpp/INIReader.h"

int main()
{
    const char section_names[] = "[service=blue]\nport=8080\n[service]\nport=80\n[path\\name]\nkey=value\n";
    INIReader distinct(section_names, sizeof(section_names) - 1);
    assert(distinct.ParseError() == 0);
    assert(distinct.Get("SERVICE=BLUE", "PORT", "") == "8080");
    assert(distinct.Get("service", "port", "") == "80");
    assert(!distinct.HasValue("service", "blue=port"));
    assert(distinct.HasSection("service=blue"));
    assert(distinct.Keys("service") == std::vector<std::string>{"port"});
    assert(distinct.Get("path\\name", "key", "") == "value");
    assert((distinct.Sections() == std::vector<std::string>{"path\\name", "service", "service=blue"}));

    INIReader reader("../examples/test.ini");

    if (reader.ParseError() < 0) {
        std::cout << "Can't load 'test.ini'\n";
        return 1;
    }
    std::cout << "Config loaded from 'test.ini': version="
              << reader.GetInteger("protocol", "version", -1) << ", unsigned version="
              << reader.GetUnsigned("protocol", "version", -1) << ", trillion="
              << reader.GetInteger64("user", "trillion", -1) << ", unsigned trillion="
              << reader.GetUnsigned64("user", "trillion", -1) << ", name="
              << reader.Get("user", "name", "UNKNOWN") << ", email="
              << reader.Get("user", "email", "UNKNOWN") << ", pi="
              << reader.GetReal("user", "pi", -1) << ", active="
              << reader.GetBoolean("user", "active", true) << "\n";
    std::cout << "Has values: user.name=" << reader.HasValue("user", "name")
              << ", user.nose=" << reader.HasValue("user", "nose") << "\n";
    std::cout << "Has sections: user=" << reader.HasSection("user")
              << ", fizz=" << reader.HasSection("fizz") << "\n";
    
    std::cout << "Sections:\n";
    std::vector<std::string> sections = reader.Sections();
    for (std::vector<std::string>::const_iterator it = sections.begin(); it != sections.end(); ++it) {
        std::cout << "- " << *it << "\n";
    }
    
    for (std::vector<std::string>::const_iterator it = sections.begin(); it != sections.end(); ++it) {
        std::cout << "Keys in section [" << *it << "]:\n";
        std::vector<std::string> keys = reader.Keys(*it);
        for (std::vector<std::string>::const_iterator kit = keys.begin(); kit != keys.end(); ++kit) {
            std::cout << "- " << *kit << "\n";
        }
    }
    
    return 0;
}

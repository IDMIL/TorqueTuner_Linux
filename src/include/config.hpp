#ifndef CONFLOAD
#define CONFLOAD
#include <sstream>
#include <fstream>
#include <unordered_map>
#include <string>

std::unordered_map<std::string, std::string> loadConfig(const std::string& filename){
    std::unordered_map<std::string, std::string> config;
    std::ifstream file(filename);
    
    std::string line;
    while (std::getline(file, line)) {
        std::istringstream is_line(line);
        if(is_line.str().find('#') == std::string::npos){
            std::string key, value;
            if (std::getline(is_line, key, '=')) {
                if( std::getline(is_line, value)){
                    printf("Loaded config value: %s = %s \n",key.c_str(),value.c_str());
                    config[key] = value;
                }
            }
        }
        else{
        }
    }
    return config;
}
#endif
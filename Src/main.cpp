#include "fflag_handler.hpp"
#include <iostream>
#include <windows.h>

int main(int argc, char* argv[]) {
    SetConsoleOutputCP(CP_UTF8);


    std::cout << R"(
============================================================================================================
============================================================================================================


 ▄▄▀▀▀████░░▒▓▄    ▄                ▄▄▄▄▄▄▄              ▄▄▄▄▄       ▄█▄▓▄  ▄▄▀▀▀████░░▒▓▄       ▄▄     ▄ 
▀  ▄     ▀███▒▓▌  █▓▓             ▄█▀▀▀█░░▒▓▓▄       ▄▄███░░▒▒▓▓▄    ▐▒▀▄▌ ▀       ▄ ███▒▓▌   ▄▓▓▒▒░   ▓▓█
  ▐▒▓      ▀██▒▓  ▒░▓            ▀▄  ▄   ▀ ░▒▓▓▄   ▄▀▀ ▄   ▀ ░▒▓▓▌    ▀██         ▐▒▓ ▀██▒▓  ▐▓▓▒░ ▀   ▓░▒
  ▐░░        ░    ▐░░               ▐▒▓    ▀█░▒▓▌   ▀ ▐▓▓   ▐█░▒▓     ▐▒▓         ▐░░   ░     ▓▒░█▌    ░░▌
  ▐░░       ▀     ▐░░               ▐░░  ▄   ▀█░░     ▐▒░  ▄█░▒▀      ▐░░         ▐░░  ▀       ▀▒░█▄   ░░▌
   ▒▌              ▒▌    ▀▄▄        ▐░░ ▐▒▌   ▐█░▌     ░▌▄▀▀▀▄▄▄▄     ▐░░          ▒▌            ▀▀▀█▄ ▐▒ 
   ▓▌       ▀▄     ▓▌      ▀▒▓▄      ▒▌  ▀      █      ▓▌   ▀▀█░▒▓▄    ▒▌          ▓▌         ▄▄▄    ▀▀▐▓ 
   █         ▒▓▄   █       ▐░▒▓▌     ▓▌        ▐▌      █      ▐█░▒▓▌   ▓▌          █        ▐▒░█▌      ▐█ 
   ▐       ▄█░▒▓ ▄ ▐     ▄▄██░▒▌     █         █       ▓      ▐█░▒▓▌   █           ▐        ▓▒░██      ▀  
 ▀▄▄   ▄▄▄█░█░░▀  █▄▄▄▄████ ░█▀      ▐        ▄▀       ▐      █░▒▓░    ▐                    ░▓▒░██▄▄▄▄█▀  
    ▀▀▀▀▀▀▀▀▀        ▀▀▀▀▀▀▀▀                ▀                 ▀▀▀                           ▀▀▀▀▀▀▀▀▀    


============================================================================================================
============================================================================================================


)";

    std::cout << "[*] Finding Roblox...\n";

    ExternalFFlagHandler handler;
    if (!handler.Initialize()) {
        std::cout << "[-] Failed to attach to Roblox process.\n";
        return 1;
    }
    else {
        std::cout << "[+} Attached to Roblox process successfuly.\n";
    }

    std::string jsonPath = "active_injection_preset.json";

    if (argc < 2) {
        std::cout << "[-] Missing JSON path argument.\n";
        std::cout << "[*] Falling back to " << jsonPath << std::endl;
        //return 1;
    }
    else {
        std::string jsonPath = argv[1];
    }


    handler.LoadOffsetsFromFile("fflags.hpp");
    handler.InjectFlagsFromJson(jsonPath);

    std::cout << "\nInjection finished. Press [Enter] to exit";
    std::cin.ignore();
    std::cin.get();

    return 0;
}
#include <iostream>

#include "battery.hpp"

int main()
{
    const auto battery = batui::find_battery();

    if (!battery)
    {
        std::cerr << "No accessible battery found :/\n";
        return 1;
    }
    
    std::cout << "Battery detected: "
        << battery->string()
        << '\n';



    return 0;
}

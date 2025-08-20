#include "../../CoreEngine/Engine.h"
#include "../../CoreEngine/Scene/Scene.h"

using namespace Kanae;

int main() {
    try {
        Engine engine;
        engine.initialize("solaris");
        
        // Your game code here
        
        engine.run();
        engine.cleanup();
        
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
}

#include "heist.h"

// The driver starts the singleton engine and catches any final exception.
int main() {
    try {
        GameEngine::getInstance().run(); 
    }
    catch (GameException& error) { 
        cout << error.what() << "\n"; 
        return 1; 
    }
    catch (...) {
        cout << "HEIST ERROR: Unexpected error stopped the game.\n";
        return 1; 
    }
    return 0;
}
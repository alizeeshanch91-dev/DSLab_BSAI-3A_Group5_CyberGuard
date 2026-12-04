#include <cstdlib>
#include "Server.h"

int main() {
    // open the browser by itself, a little after the server starts
#ifdef _WIN32
    system("start \"\" cmd /c \"timeout /t 2 >nul & start http://localhost:8080\"");
#elif __APPLE__
    system("(sleep 1; open http://localhost:8080) &");
#else
    system("(sleep 1; xdg-open http://localhost:8080) &");
#endif

    runServer(8080);
    return 0;
}
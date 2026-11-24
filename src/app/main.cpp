// FASTagram - program entry point.
//
// main() is kept as small as possible: all of the real work lives in the
// Application class (src/app/Application.h), as the handbook requires.

#include "app/Application.h"

int main()
{
    Application app;
    app.run();
    return 0;
}

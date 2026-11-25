#pragma once

#include "services/AppServices.h"

// SampleDataSeeder fills an EMPTY FASTagram with sample data the first time
// the program runs (when there is no users.dat yet). Handbook 3.4: "other
// users are accounts ... created through sign-up or supplied as sample data".
//
// Everything is created through the normal managers (sign-up, follow, post,
// comment, like, chat, join), exactly as a user would do it - so the sample
// data follows every rule, and its notifications and activity-log lines are
// real too. Afterwards it is saved like any other data.
//
// Every sample account uses the password "fast1234" (written in README.txt).
// The pictures are the generated artwork in resources/images/art.
class SampleDataSeeder
{
public:
    static const char* SAMPLE_PASSWORD;

    static void seed(AppServices& services);
};

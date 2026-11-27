#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>

#include "../include/json.h"
#include "../include/musicbrainz.h"
#include "../include/cli.h"

//todo add chromaprint for acoustid maybe later
//todo album cover bizness
//todo implement help.h

int main(int argc, char **argv) {
    return parse_args(argc, argv);
}


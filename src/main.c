#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdbool.h>
#include <curl/curl.h>

#include "../include/json.h"
#include "../include/musicbrainz.h"
#include "../include/cli.h"

//todo add chromaprint for acoustid maybe later
//todo album cover bizness
//todo implement help.h

int main(int argc, char **argv) {
    if (argc < 2) {
	printf("Please specify audio file\n");
	return 1;
    }
    taglib_set_strings_unicode(1);
    filename = strdup(argv[1]);

    TagLib_File *file = taglib_file_new(argv[1]);
    if (!file) {
        fprintf(stderr, "Could not open file\n");
        return 1;
    }

    TagLib_Tag *tag = taglib_file_tag(file);
    if (!tag) {
        fprintf(stderr, "Could not read tags\n");
        taglib_file_free(file);
        return 1;
    }

    char *artist = taglib_property_get(file, "albumartist") != NULL ? *taglib_property_get(file, "albumartist") : taglib_tag_artist(tag);
    char *album = taglib_tag_album(tag);
    printf("Artist: %s\nAlbum: %s\n", artist, album);
    if (strcmp(artist, "") == 0 && strcmp(album, "") == 0) {
      printf("No artist and album specified!\n");
      get_album_artist_from_input(&artist, &album);
    }
    search_album(artist, album);
   
    if (album_json == NULL) {
      fprintf(stderr, "Album JSON is null!\n");
      curl_global_cleanup();
    }
    tag_file(file, tag);

    curl_global_cleanup();
    return 0;
}


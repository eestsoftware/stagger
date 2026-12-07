#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <curl/curl.h>

#include "../include/json.h"
#include "../include/musicbrainz.h"
#include "../include/cli.h"

//todo add chromaprint for acoustid maybe later

void get_album_from_search(char** artist, char**album) {
    get_artist_album_from_metadata(artist, album);

    if (verbose)
      printf("Artist: %s\nAlbum: %s\n", *artist, *album);

    if ((strcmp(*artist, "") == 0 && strcmp(*album, "") == 0) || (strcmp(*artist, " ") == 0 && strcmp(*album, " ") == 0)) {
	printf("No artist and album specified!\n");
	get_album_artist_from_input(artist, album);
    }

    search_album(*artist, *album); // go through the gauntlet until album_json is not null
}

int main(int argc, char **argv) {
    char *artist = "";
    char *album = "";
    char *custom_id = "";

    if (parse_args(argc, argv, &artist, &album, &custom_id))
	return 1;

    taglib_set_strings_unicode(1);
    get_files(argc, argv);
    if (files.size < 1) {
	printf("Got no files!\n");
	return 1;
    }
    if (track_count <= 0)
	track_count = files.size;

    if (list_tags) {
	for (size_t i = 0; i < files.size; ++i) {
	    TagLib_File *file = files.items[i].file;
	    printf(COLOR_GREEN"File:"COLOR_YELLOW" %s."COLOR_RESET"\n", files.items[i].filename);
	    char **keys = taglib_property_keys(file);
	    if (keys == NULL) {
	      printf("Couldn't get keys for file.\n\n");
	      continue;
	    }
	    for (size_t j = 0; keys[j]; ++j) {
		char** prop = taglib_property_get(file, keys[j]);
		if (prop != NULL)
		  printf("  "COLOR_BLUE"%s:"COLOR_RESET" %s\n", keys[j], *prop);
		else
		  printf("  "COLOR_BLUE"%s:"COLOR_RESET" \n", keys[j]);
	    }
	    printf("\n");
	    taglib_property_free(keys);
	}
	return 0;
    }

    if (!offline) {
      while(album_json == NULL && !do_abort) {
	if (releases_json == NULL) {
	  if (strlen(custom_id) < 1) {
	    get_album_from_search(&artist, &album);
	  } else {
	    int got_from_id = try_get_album_from_id(custom_id);
	    if (got_from_id == 1) {
	      printf("Could not get album from ID!\nFalling back to using Artist and Album.\n");
	      get_album_from_search(&artist, &album);
	    }
	  }
	} else {
	  search_album(artist, album);
	}
	
	if (album_json != NULL) {
	  tag_files();
	} else if (verbose) {
	  fprintf(stderr, "Album JSON is null!\n");
	}
      }

      if (album_json != NULL) {
	cJSON_Delete(album_json);
	album_json = NULL;
      }

    } else {
      tag_files_offline();
    }

    curl_global_cleanup();
    return 0;
}


#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdbool.h>
#include <curl/curl.h>
#include <sys/stat.h>
#include <dirent.h>

#include "../include/cli.h"
#include "../include/json.h"
#include "../include/musicbrainz.h"

Files files;
//todo store track filenames in a dynamic array, alongside album tracklist for multi-matching

void get_album_artist_from_input(char **artist, char **album) {
  *artist = malloc(128);
  *album = malloc(128);
  if (*artist == NULL || *album == NULL) {
    printf("Out of memory\n");
    return;
  }

  printf("\nEnter artist name: ");
  if (fgets(*artist, 128, stdin) == NULL) {
    free(*artist);
    free(*album);
    return;
  }
  (*artist)[strcspn(*artist, "\n")] = '\0';

  printf("Enter album name: ");
  if (fgets(*album, 128, stdin) == NULL) {
    free(*artist);
    free(*album);
    return;
  }
  (*album)[strcspn(*album, "\n")] = '\0';
}

void search_album(char *artist, char *album) {
    Memory chunk;
    musicbrainz_search(&chunk, artist, album);

    int result = parse_json(&chunk);

    if (result > 10) {
      printf("Getting tags\n");
      get_tags_from_release(&chunk, result - 10);
    } else if (result == 2) {
      return;
    } else if (result == 1) {
      get_album_artist_from_input(&artist, &album);
      search_album(artist, album);
    }
}

int result_options_select() {
    printf(COLOR_CYAN"E"COLOR_RESET"nter search, use "COLOR_CYAN"I"COLOR_RESET"d, a"COLOR_CYAN"B"COLOR_RESET"ort? ");
    //printf("\n");
    getchar();

    while(true) {
      char ch;
      ch = getchar();

      int release_num = ch - '0';
      if (ch == '\n' || ch == ' ')
	release_num = 1;
      if (release_num > 0 && release_num <= 9)
	return 10 + release_num;

      int c;
      while ((c = getchar()) != '\n' && c != EOF) {
	/* discard the rest of the line */
      }

      switch(tolower(ch)) {
      case 'e':
	return 1;
	break;
      case 'b':
	printf("\nAborting.\n");
	return 2;
	break;
      case 'i':
	return 3;
	break;
      }
      printf("Unrecognized input.\n> ");
    }
}

int tracklist_options_select(cJSON *tracks, size_t track_count) {
    printf(COLOR_CYAN"A"COLOR_RESET"pply to all, select to "COLOR_CYAN"S"COLOR_RESET"kip, select to "COLOR_CYAN"M"COLOR_RESET"ove, a"COLOR_CYAN"B"COLOR_RESET"ort? ");
    //printf("\n");
    bool going_to_select = false;
    bool select_move = false;

    while(true) {
      char ch;
      ch = getchar();

      switch(tolower(ch)) {
      case 'a':
	return 0;
	break;
      case 'b':
	printf("\nAborting.\n");
	return 1;
	break;
      case 's':
	going_to_select = true;
	break;
      case 'm':
	going_to_select = true;
	select_move = true;
	break;
      }
      if (going_to_select)
	break;
      printf("Unrecognized input.\n> ");
    }

    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF) {
      /* discard */
    }

    for (size_t i = 0; i < files.size; ++i) 
      printf(COLOR_CYAN"%02ld."COLOR_YELLOW" %s\n"COLOR_RESET, i + 1, files.items[i].filename);
    printf("Select file to %s.\n", select_move ? "move" : "skip");

    int file_idx = 0;

    while(file_idx <= 0 || file_idx >= (int)files.size) {
      printf(">");
      char file_idx_str[16];
      if (fgets(file_idx_str, 16, stdin) == NULL) {
	return 2;
      }
      file_idx_str[strcspn(file_idx_str, "\n")] = '\0';
      file_idx = atoi(file_idx_str) - 1;
      if (file_idx <= 0 || file_idx >= (int)files.size)
	printf("\nInput should be a number between 1 and %ld.\n", files.size);
    }
    files.items[file_idx].track = NULL;
    if (!select_move)
      return 2;
    print_tracklist_and_files(tracks);
    printf("Select track to move to.\n");

    int track_idx = 0;

    while(track_idx <= 0 || track_idx >= (int)track_count) {
      printf(">");
      char track_idx_str[16];
      if (fgets(track_idx_str, 16, stdin) == NULL) {
	return 2;
      }
      track_idx_str[strcspn(track_idx_str, "\n")] = '\0';
      track_idx = atoi(track_idx_str) - 1;
      if (track_idx <= 0 || track_idx >= (int)track_count)
	printf("\nInput should be a number between 1 and %ld.\n", track_count);
    }
    files.items[file_idx].track = cJSON_GetArrayItem(tracks, track_idx);
    return 2;
}


static char *join_path(const char *dir, const char *name) {
    size_t dir_len = strlen(dir);
    size_t name_len = strlen(name);
    int needs_slash = dir_len > 0 && dir[dir_len - 1] != '/';

    char *path = malloc(dir_len + needs_slash + name_len + 1);
    if (path == NULL) {
        return NULL;
    }

    snprintf(path, dir_len + needs_slash + name_len + 1,
             "%s%s%s", dir, needs_slash ? "/" : "", name);
    return path;
}

void append_track_from_path(char *file_path) {
  FileTrack track = {0};
  track.file = taglib_file_new(file_path);

  if (!track.file) {
    fprintf(stderr, "Could not open file at %s\n", file_path);
    taglib_file_free(track.file);
    return;
  }

  TagLib_Tag *tag = taglib_file_tag(track.file);
  if (!tag) {
    fprintf(stderr, "Could not read tags at %s\n", file_path);
    taglib_file_free(track.file);
    return;
  }

  track.filename = strdup(file_path);
  track.track = NULL;

  da_append(files, track);
}

int parse_args(int argc, char **argv) {
    if (argc < 2) {
	printf("Please specify audio file\n");
	return 1;
    }
    taglib_set_strings_unicode(1);

    struct stat info;
    for (int i = 1; i < argc; ++i) {
      if (stat(argv[i], &info) == 0 && S_ISDIR(info.st_mode)) {
	DIR *dp = opendir(argv[i]);
	//printf("Got dir at %s\n", argv[i]);

	if (dp == NULL) {
	  perror("opendir");
	  return 1;
	}

	struct dirent *entry;
	while ((entry = readdir(dp)) != NULL) {
	  if (strcmp(entry->d_name, ".") == 0 ||
	      strcmp(entry->d_name, "..") == 0) {
            continue;
	  }

	  char* dir_path = join_path(argv[i], entry->d_name);
	  //printf("%s\n", dir_path);
	  append_track_from_path(dir_path);
	}

	closedir(dp);
      } else {
	append_track_from_path(argv[i]);
      }
    }

    char *artist = "";
    char *album = "";

    for (size_t i = 0; i < files.size; ++i) {
      //printf("%ld getting for %s\n", i, files.items[i].filename);
	TagLib_Tag *tag = taglib_file_tag(files.items[i].file);

	if (!tag) {
	    fprintf(stderr, "Could not read tags at %s\n", files.items[i].filename);
	    return 1;
	}

	if (strlen(artist) < 1)
	  artist = taglib_property_get(files.items[i].file, "albumartist") != NULL ? *taglib_property_get(files.items[i].file, "albumartist") : taglib_tag_artist(tag);
	if (strlen(album) < 1)
	  album = taglib_tag_album(tag);
    }

    printf("Artist: %s\nAlbum: %s\n", artist, album);
    if (strcmp(artist, "") == 0 && strcmp(album, "") == 0) {
      printf("No artist and album specified!\n");
      get_album_artist_from_input(&artist, &album);
    }
    search_album(artist, album);
   
    if (album_json == NULL) {
      fprintf(stderr, "Album JSON is null!\n");
      curl_global_cleanup();
      return 1;
    }
    tag_files();

    curl_global_cleanup();
    return 0;
}

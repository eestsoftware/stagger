#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdbool.h>
#include <curl/curl.h>
#include <sys/stat.h>
#include <dirent.h>
#include <libgen.h>
#include <getopt.h>

#include "../include/cli.h"
#include "../include/json.h"
#include "../include/musicbrainz.h"

#define HELP_IMPLEMENTATION
#include "../thirdparty/help.h"

Files files;

bool verbose = false, quiet = false, length_only = false, title_only = false, get_album_cover = false, save_album_cover = false, recursive = false, file_name_only = false, list_tags = false, offline = false;
StringArray override_tags;
int track_count;
char *custom_album_cover_file = "";
bool do_abort = false;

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
void get_album_id_from_input(char **id) {
  *id = malloc(128);
  if (*id == NULL) {
    printf("Out of memory\n");
    return;
  }

  printf("\nEnter release MusicBrainz ID: ");
  if (fgets(*id, 128, stdin) == NULL) {
    free(*id);
    return;
  }
  (*id)[strcspn(*id, "\n")] = '\0';
}

int result_options_select() {
    printf(COLOR_CYAN"E"COLOR_RESET"nter search, use "COLOR_CYAN"I"COLOR_RESET"d, a"COLOR_CYAN"B"COLOR_RESET"ort? ");
    //printf("\n");

    cJSON *releases = cJSON_GetObjectItemCaseSensitive(releases_json, "releases");
    size_t limit = cJSON_GetArraySize(releases);

    while(true) {
      char ch;
      ch = getchar();

      int release_num = ch - '0';
      //if (ch == '\n' || ch == ' ')
      //release_num = 1;
      if (release_num > 0 && release_num <= (int)limit)
	return 10 + release_num;

      switch(tolower(ch)) {
      case 'e':
	return 1;
	break;
      case 'b':
	printf("\nAborting.\n");
	do_abort = true;
	return 2;
	break;
      case 'i':
	return 3;
	break;
      }
      if (ch != ' ' && ch != '\n') {
	printf("Unrecognized input. Expected: number (1-%ld), E, I, B.\n> ", limit);
      } 
    }
}


void search_album(char *artist, char *album) {
  int json_result = 1;
  if (releases_json == NULL) {
    Memory chunk;
    musicbrainz_search(&chunk, artist, album);
    json_result = parse_releases_json(&chunk);
  } else {
    cJSON *releases = cJSON_GetObjectItemCaseSensitive(releases_json, "releases");
    json_result = cJSON_GetArraySize(releases) <= 0;
    print_releases();
  }

  while(true) {
    if (!quiet) {
      if (json_result == 1)
	printf("No results found!\n");
      printf(COLOR_PURPLE "What to do?\n" COLOR_RESET);
      if (json_result == 0)
	printf("Selection # (Default: " COLOR_CYAN "1" COLOR_RESET "), ");
    }

    int result = json_result == 0 ? 11 : 2;
    int ch;
    if (!quiet)
      result = result_options_select();

    if (result > 10 && json_result == 0) {
      if (verbose)
	printf("Getting tags\n");
      get_tags_from_release(result - 10);
      return;
    } else if (result == 2) {
      return;
    } else if (result == 3) {
      char *mbid;
      while ((ch = getchar()) != '\n' && ch != EOF) {}
      get_album_id_from_input(&mbid);
      int got_from_id = try_get_album_from_id(mbid);
      if (verbose)
	printf("Did get album from id? %d\n", got_from_id);
      free(mbid);
      if (got_from_id == 1)
	continue;
      else
	return;
    } else if (result == 1) {
      cJSON_Delete(releases_json);
      releases_json = NULL;
      while ((ch = getchar()) != '\n' && ch != EOF) {}
      get_album_artist_from_input(&artist, &album);
      search_album(artist, album);
      return;
    }
  }
}

void get_int_input(int* idx, int limit) {
  *idx = -1;

  while(*idx < 0 || *idx >= limit) {
    printf(">");
    char track_idx_str[16];
    if (fgets(track_idx_str, 16, stdin) == NULL) {
      return;
    }
    track_idx_str[strcspn(track_idx_str, "\n")] = '\0';
    *idx = atoi(track_idx_str) - 1;
    if (*idx < 0 || *idx >= limit)
      printf("\nInput should be a number between 1 and %d.\n", limit);
  }
}

int tracklist_options_select(cJSON *medias) {
    printf(COLOR_CYAN"A"COLOR_RESET"pply to all, select to "COLOR_CYAN"S"COLOR_RESET"kip, select to "COLOR_CYAN"M"COLOR_RESET"ove, "COLOR_CYAN"R"COLOR_RESET"eturn to release select, a"COLOR_CYAN"B"COLOR_RESET"ort? ");
    //printf("\n");
    bool going_to_select = false;
    bool select_move = false;

    /*int c;
    while ((c = getchar()) != '\n' && c != EOF) {
       discard the rest of the line 
    }*/

    while(true) {
      char ch;
      ch = getchar();

      switch(tolower(ch)) {
      case 'a':
	return 0;
	break;
      case 'b':
	printf("\nAborting.\n");
	do_abort = true;
	return 1;
	break;
      case 'r':
	cJSON_Delete(album_json);
	album_json = NULL;
	for (size_t i = 0; i < files.size; ++i) {
	  files.items[i].track = NULL;
	}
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
     if (ch != ' ' && ch != '\n') {
       printf("Unrecognized input. Expected: A, S, M, R, B.\n> ");
     } 
    }

    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF) {}

    for (size_t i = 0; i < files.size; ++i) 
      printf(COLOR_CYAN"%ld)"COLOR_YELLOW" %s\n"COLOR_RESET, i + 1, strrchr(files.items[i].filename, '/'));
    printf("Select number of file to %s.\n", select_move ? "move" : "skip");

    int file_idx = 0;
    get_int_input(&file_idx, files.size);
    files.items[file_idx].track = NULL;

    if (!select_move)
      return 2;
    size_t disc_amt = cJSON_GetArraySize(medias);
    int disc_idx = 0;
    print_tracklist_and_files(medias);
    if (disc_amt > 1) {
      printf("Enter disc number of desired track.\n");
    get_int_input(&disc_idx, disc_amt);
    }
    printf("Enter track number to move to.\n");

    int track_idx = 0;
    cJSON *tracks = cJSON_GetObjectItemCaseSensitive(cJSON_GetArrayItem(medias, disc_idx), "tracks");
    get_int_input(&track_idx, cJSON_GetArraySize(tracks));

    files.items[file_idx].track = cJSON_GetArrayItem(tracks, track_idx);
    return 2;
}

void save_album_cover_from_tmp() {
  if (verbose)
    printf("Saving album cover.\n");
  char *path = dirname(strdup(files.items[0].filename));
  strcat(path, "/cover.jpg");
  if (verbose)
    printf("Path is: %s\n", path);
  FILE *src = fopen("/tmp/musicbrainz-cover.jpg", "r");
  FILE *dst = fopen(path, "w");
  if (src == NULL) {
    printf("Error reading /tmp/musicbrainz-cover.jpg\n");
    free(path);
    return;
  }
  if (dst == NULL) {
    printf("Error getting path %s.\n", path);
    fclose(src);
    free(path);
    return;
  }

  char buffer[8192];
  size_t n;

  while ((n = fread(buffer, 1, sizeof(buffer), src)) > 0) {
    if (fwrite(buffer, 1, n, dst) != n) {
      printf("Error writing to %s.\n", path);
      break;
    }
  }

  if (ferror(src)) {
      printf("Error saving album cover.\n");
  } else {
    printf("Saved album cover to %s.\n", path);
  }

  fclose(src);
  fclose(dst);
  free(path);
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
  if (strstr(file_path, ".jpg") != NULL || strstr(file_path, ".png") != NULL || strstr(file_path, ".jpeg") != NULL) {
    if (verbose)
      printf("Ignoring image file in directory %s\n", file_path);
    return;
  }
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

static const struct option long_options[] = {
    {"help"		, no_argument, 0,	'h'},
    {"artist_override"	, required_argument, 0, 'a'},
    {"album_override"	, required_argument, 0,	'A'},
    {"id_override"	, required_argument, 0,	'i'},
    {"track_override"	, required_argument, 0,	't'},
    {"list_tags"	, no_argument, 0, 'l'},
    {"override_tags"	, required_argument, 0, 'o'},
    {"offline"	, no_argument, 0, 'O'},
    {"get_album_cover"	, no_argument, 0,	'g'},
    {"custom_album_cover"	, required_argument, 0,	'c'},
    {"save_album_cover"	, no_argument, 0,	's'},
    {"length_only"	, no_argument, 0,	'L'},
    {"title_only"	, no_argument, 0,	'T'},
    {"file_name_only"	, no_argument, 0,	'F'},
    {"verbose"	, no_argument, 0,	'v'},
    {"recursive"	, no_argument, 0,	'r'},
    {"quiet"	, no_argument, 0,	'q'},
    {0, 0, 0, 0}
};
const struct desc_information arg_desc[] = {
    {0, 40, "OFFS", 0},
    {0, 55, "WRAP", 0},
    { "Print help menu and exit."	, OPTION	, "",	'h' },
    { "Print verbose output."	, OPTION	, "",	'v' },
    { "Search directories recursively"	, OPTION	, "",	'r' },
    { "Do not prompt for user input, and always select the default option when asked."	, OPTION	, "",	'q' },

    { " Search:", HEADING	, "", 0 },
    { "Set default artist to search MusicBrainz for, disregarding file metadata.", OPTION, "<ARTIST>", 'a' },
    { "Set default album to search MusicBrainz for, disregarding file metadata.", OPTION, "<ALBUM>", 'A' },
    { "Set MusicBrainz release ID to search for, skipping search by artist and album.", OPTION, "<ID>", 'i' },
    { "Set total track count of the album, instead of relying on file amount. (this is used for sorting release output)", OPTION, "<TRACK-COUNT>", 't' },

    { " Tag Editing:", HEADING	, "", 0 },
    { "List all tags in specified files metadata and exit.", OPTION, "", 'l' },
    { "Add manually specified tag override to each file when saving. Can specify multiple, seperated by semicolon.", OPTION, "<TAG=VALUE;...>", 'o' },
    { "Specify custom album cover file to embed."	, OPTION, "<FILEPATH>",	'c' },
    { "Don't get tags from MusicBrainz, and don't search for cover if -g is enabled. Useful with -o, --override_tags and -c, --custom-album_cover for manual tag editing."	, OPTION, "",	'O' },
    { "Get album cover from coverartarchive.org, and embed it."	, OPTION, "",	'g' },
    { "Save album cover next to files when getting it from coverartarchive.org."	, OPTION, "",	's' },

    { " Track Matching:", HEADING	, "", 0 },
    { "Match tracks using ONLY the track length."	, OPTION, "",	'L' },
    { "Match tracks using ONLY the track title."	, OPTION, "",	'T' },
    { "Match track names using the filename, disregarding metadata."	, OPTION, "",	'F' },
    { "\nMade by Silenceman (eestsoftware@gmail.com)", HEADING	, "NOCOL", 0 },
    { "Github: https://github.com/eestsoftware/stagger", HEADING	, "NOCOL", 0},
    { "\nstagger v" STAGGER_VERSION, HEADING	, "NOCOL", 0},
    {0, 0, 0, 0},
};

void get_files_in_directory(char *dir_name) {
  struct stat info;
  DIR *dp = opendir(dir_name);
  //printf("Got dir at %s\n", argv[i]);

  if (dp == NULL) {
    perror("opendir");
    return;
  }

  struct dirent *entry;
  while ((entry = readdir(dp)) != NULL) {
    if (strcmp(entry->d_name, ".") == 0 ||
	strcmp(entry->d_name, "..") == 0) {
      continue;
    }
    char* dir_path = join_path(dir_name, entry->d_name);

    if (stat(dir_path, &info) == 0 && S_ISDIR(info.st_mode)) {
      if (recursive) {
	if (verbose)
	  printf("Searching recursive directory %s.\n", dir_path);
	get_files_in_directory(dir_path);
      } else if (verbose) {
	printf("Skipping directory %s.\n", dir_path);
      }
      continue;
    }

    //printf("%s\n", dir_path);
    append_track_from_path(dir_path);
  }

  closedir(dp);
}

void get_files(int argc, char **argv) {
  struct stat info;
  for (int i = optind; i < argc; ++i) {
    if (stat(argv[i], &info) == 0 && S_ISDIR(info.st_mode)) {
      get_files_in_directory(argv[i]);
    } else {
      append_track_from_path(argv[i]);
    }
  }
}

void get_artist_album_from_metadata(char **artist, char**album) {
  for (size_t i = 0; i < files.size && (strlen(*artist) < 1 || strlen(*album) < 1); ++i) {
    //printf("%ld getting for %s\n", i, files.items[i].filename);
    TagLib_Tag *tag = taglib_file_tag(files.items[i].file);

    if (!tag) {
      fprintf(stderr, "Could not read tags at %s\n", files.items[i].filename);
      continue;
    }

    if (strlen(*artist) < 1)
      *artist = taglib_property_get(files.items[i].file, "albumartist") != NULL ? *taglib_property_get(files.items[i].file, "albumartist") : taglib_tag_artist(tag);
    if (strlen(*album) < 1)
      *album = taglib_tag_album(tag);
  }
}

int parse_args(int argc, char **argv, char **artist, char **album, char **custom_id) {
    track_count = -1;
    char opt;
    while ((opt = getopt_long(argc, argv, "hgsLTFvqrlOa:A:i:t:o:c:", long_options, NULL)) != -1) {
	switch(opt) {
	case 'v':
	    verbose = true;
	    break;
	case 'q':
	    quiet = true;
	    break;
	case 'r':
	    recursive = true;
	    break;
	case 'g':
	    get_album_cover = true;
	    break;
	case 's':
	    save_album_cover = true;
	    break;
	case 'L':
	    length_only = true;
	    break;
	case 'T':
	    title_only = true;
	    break;
	case 'F':
	    file_name_only = true;
	    break;
	case 'a':
	  *artist = optarg;
	  break;
	case 'A':
	  *album = optarg;
	  break;
	case 'i':
	  *custom_id = optarg;
	  break;
	case 't':
	  track_count = atoi(optarg);
	  if (track_count <= 0) {
	      printf("Track count override must be more than zero. Ignoring.\n");
	  }
	  break;
	case 'c':
	  custom_album_cover_file = optarg;
	  break;
	case 'l':
	  list_tags = true;
	  break;
	case 'O':
	  offline = true;
	  break;
	case 'o':
	  char *tags = strdup(optarg);
	  if (strchr(tags, '=') == NULL) {
	    printf("Improperly formatted override tags. Must contain at least one '='.\ne.g. \"genre=Hip-Hop\"\n");
	    return 1;
	  }
	  char* token = strtok(tags, "=");
	  bool last_was_splitter = false;
	  while (token != NULL) {
	    da_append(override_tags, token);
	    token = strtok(NULL, last_was_splitter ? "=" : ";");
	    last_was_splitter = !last_was_splitter;
	  }
	  if (last_was_splitter) {
	    printf("Improperly formatted override tags. Each override must contain at least one '='.\ne.g. \"genre=Hip-Hop;label=Shaman Work\"\n");
	    return 1;
	  }
	  if (verbose) {
	    for (size_t i = 0; i < override_tags.size; i += 2) {
	      printf("override tag %s with value %s\n", override_tags.items[i], override_tags.items[i + 1]);
	    }
	  }
	  break;
	default:
	case 'h':
	    print_help(arg_desc, long_options, argv[0], "[OPTIONS] [FILES]");
	    return 1;
	    break;
	}
    }

    if (length_only && title_only) {
	printf("-L, --length_only and -T, --title_only are mutually exclusive. Ignoring both.\n");
	length_only = false;
	title_only = false;
    }
    if (get_album_cover && strcmp(custom_album_cover_file, "") != 0) {
	printf("-c, --custom_album_cover_file and -g, --get_album_cover are mutually exclusive. Ignoring --get_album_cover.\n");
	get_album_cover = false;
    }
    if (save_album_cover && !get_album_cover) 
	printf("-s, --save-album_cover has no effect without -g, --get_album_cover.\n");

    if (optind >= argc) {
	printf("Please specify audio file. Use --help for more information.\n");
	return 1;
    }
    return 0;
}

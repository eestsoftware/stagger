#ifndef CLI_H
#define CLI_H

#include <cjson/cJSON.h>
#include "tag_c.h"

#define STAGGER_VERSION "0.2.1"

#define COLOR_RED	"\x1b[31m"
#define COLOR_GREEN	"\x1b[32m"
#define COLOR_YELLOW	"\x1b[33m"
#define COLOR_BLUE	"\x1b[34m"
#define COLOR_PURPLE	"\x1b[35m"
#define COLOR_CYAN	"\x1b[36m"
#define COLOR_RESET	"\x1b[0m"

typedef struct FileTrack {
    TagLib_File *file;
    char *filename;
    cJSON *track;
    float match_percent;//to not recalculate it each time
    short disc_idx;//for more ease
} FileTrack;

typedef struct Files {
    FileTrack *items;
    size_t capacity;
    size_t size;
} Files;

typedef struct Tracks {
    cJSON *items;
    size_t capacity;
    size_t size;
} Tracks;

typedef struct StringArray {
    char **items;
    size_t capacity;
    size_t size;
} StringArray;

#define da_append(xs, x)\
do {\
if (xs.size >= xs.capacity) {\
if (xs.capacity == 0) xs.capacity = 16;\
else xs.capacity *= 2;\
xs.items = realloc(xs.items, xs.capacity*sizeof(*xs.items));\
}\
xs.items[xs.size++] = x;\
} while(0)

extern Files files;
extern bool verbose, quiet, length_only, title_only, get_album_cover, save_album_cover, recursive, file_name_only, list_tags, offline;
extern int track_count;
extern StringArray override_tags;
extern char *custom_album_cover_file;
extern bool do_abort;

void get_album_artist_from_input(char **artist, char **album);
void get_album_id_from_input(char **id);
void search_album(char *artist, char *album);

int result_options_select(void);
int tracklist_options_select(cJSON *medias);

void save_album_cover_from_tmp();

void get_files(int argc, char **argv);
void get_artist_album_from_metadata(char **artist, char**album);
int parse_args(int argc, char **argv, char **artist, char **album, char **custom_id);

#endif

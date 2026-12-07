#ifndef JSON_H
#define JSON_H

#include "./musicbrainz.h"
#include <cjson/cJSON.h>
#include "tag_c.h"

extern cJSON *album_json;
extern cJSON *releases_json;

typedef struct ReleaseOrderInfo {
    int difference;
    int idx;
} ReleaseOrderInfo;

extern ReleaseOrderInfo releases_order[5];

int get_json_property_int(cJSON *json, char* prop_name);
char* get_json_property_string(cJSON *json, char* prop_name);

void strconvert(char *str);
void strconvertgenre(char *str);

void get_artist_credits(cJSON *artists, char all_artists[256], bool split_by_semicolon);
void get_artist_mbid(cJSON *artists, char all_artists[512]);

void print_releases();
void print_tracklist_and_files(cJSON *tracks);

int parse_releases_json(Memory *chunk);
int get_tags_from_release(int release_num);
int try_get_album_from_id(char *id);

char* get_album_cover_url(char* memory, size_t size);

int tag_files_offline();
int tag_files();

#endif

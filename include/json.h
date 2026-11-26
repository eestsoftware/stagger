#ifndef JSON_H
#define JSON_H

#include <cjson/cJSON.h>
#include "tag_c.h"

#include "./musicbrainz.h"

extern cJSON *album_json;

int get_json_property_int(cJSON *json, char* prop_name);
char* get_json_property_string(cJSON *json, char* prop_name);

void strconvert(char *str);
void strconvertgenre(char *str);

void get_artist_credits(cJSON *artists, char all_artists[256], bool split_by_semicolon);
int get_tags_from_release(Memory *chunk, int release_num);

void get_artist_mbid(cJSON *artists, char all_artists[512]);

int parse_json(Memory *chunk); 
int tag_file(TagLib_File *file, TagLib_Tag *tag);

#endif

#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <ctype.h>
#include <unistd.h>
#include <cjson/cJSON.h>

#include "../include/json.h"
#include "../include/cli.h"
#include "../include/musicbrainz.h"

cJSON *album_json = NULL;

int get_json_property_int(cJSON *json, char* prop_name) {
  const cJSON *prop = cJSON_GetObjectItemCaseSensitive(json, prop_name);
  if (!cJSON_IsNumber(prop))
    return 0;
  return prop->valueint;
}

char* get_json_property_string(cJSON *json, char* prop_name) {
  const cJSON *prop = cJSON_GetObjectItemCaseSensitive(json, prop_name);
  if (!cJSON_IsString(prop))
    return "";
  return prop->valuestring;
}

void strconvert(char *str) {
  for(int i = 0; str[i]; i++){
    str[i] = tolower(str[i]);
    if (str[i] == ',')
      str[i] = ' ';
  }
}

void strconvertgenre(char *str) {
  bool last_was_space = false;
  for(int i = 0; str[i]; i++){
    if (i == 0 || last_was_space)
      str[i] = toupper(str[i]);
    last_was_space = str[i] == ' ';
  }
}

float str_deep_match(char *file_name, char *track_name) {
  size_t match = 0;
  size_t streak = 0;
  size_t track_len = strlen(track_name);
  //printf("\nMatching: %s file with %s track\n", file_name, track_name);
  for (int i = 0; file_name[i]; ++i) {
    //printf("Tried a match at '%c' pos %d with track_name '%c' at streak %ld\n", file_name[i], i, track_name[streak], streak);
    if (file_name[i] == track_name[streak]) {
      //printf("Hit!\n");
      ++streak;
      if (streak >= match)
	match = streak;
    } else {
      streak = 0;
    }
  }
  float percent = (float)match / (float)track_len;
  printf("\nmatch is:%f%%\n", percent * 100);
  return percent;
}


void get_artist_credits(cJSON *artists, char all_artists[256], bool split_by_semicolon) {
  strcpy(all_artists, "");

  cJSON *artist = NULL;
  cJSON_ArrayForEach(artist, artists) {
    char *artist_name = get_json_property_string(artist, "name");
    strcat(all_artists, artist_name);

    char *joinphrase = get_json_property_string(artist, "joinphrase");
    if (split_by_semicolon && strcmp(joinphrase, "") != 0)
      joinphrase = "; ";
    strcat(all_artists, joinphrase);
  }
}

int get_tags_from_release(Memory *chunk, int release_num) {
    cJSON *json = cJSON_ParseWithLength(chunk->memory, chunk->size);
    if (!json) {
      fprintf(stderr, "Invalid JSON response\n");
      return 1;
    }
    cJSON *releases = cJSON_GetObjectItemCaseSensitive(json, "releases");
    if (!cJSON_IsArray(releases))
      return 1;
    size_t amt = 1;
    cJSON *release = NULL;
    char *release_id = "";

    cJSON_ArrayForEach(release, releases) {
      if (amt == (size_t)release_num) {
        cJSON *id = cJSON_GetObjectItemCaseSensitive(release, "id");

        if (!cJSON_IsString(id)) 
	  return 1;
	release_id = strdup(id->valuestring);
	goto end;
      }
      ++amt;
    }

 end:
    cJSON_Delete(json);
    Memory album_chunk;
    sleep(1);
    printf("ID: %s\n", release_id);
    get_album_info_by_id(&album_chunk, release_id);
    free(release_id);

    album_json = cJSON_ParseWithLength(album_chunk.memory, album_chunk.size);
    if (!album_json) {
      fprintf(stderr, "Invalid JSON response\n");
      return 1;
    }
    free(album_chunk.memory);
    return 0;
}

void get_artist_mbid(cJSON *artists, char all_artists[512]) {
  strcpy(all_artists, "");

  cJSON *artist = NULL;
  cJSON_ArrayForEach(artist, artists) {
    cJSON *sub_artist = cJSON_GetObjectItemCaseSensitive(artist, "artist");
    char *artist_id = get_json_property_string(sub_artist, "id");
    strcat(all_artists, artist_id);

    char *joinphrase = get_json_property_string(artist, "joinphrase");
    if (strcmp(joinphrase, "") != 0)
      strcat(all_artists, "; ");
  }
}

int parse_json(Memory *chunk) {
    cJSON *json = cJSON_ParseWithLength(chunk->memory, chunk->size);
    if (!json) {
      fprintf(stderr, "Invalid JSON response\n");
      return 1;
    }
    cJSON *releases = cJSON_GetObjectItemCaseSensitive(json, "releases");
    bool got_a_release = false;
    if (cJSON_IsArray(releases)) {
      size_t amt = 1;
      cJSON *release = NULL;

      cJSON_ArrayForEach(release, releases) {
	got_a_release = true;
	printf("%ld)\n", amt);
        cJSON *title = cJSON_GetObjectItemCaseSensitive(release, "title");

        if (cJSON_IsString(title)) {
	  printf("  Title: %s\n", title->valuestring);
        }

	printf("  Artist(s): ");
	cJSON *artists = cJSON_GetObjectItemCaseSensitive(release, "artist-credit");
	char all_artists[256];
	get_artist_credits(artists, all_artists, false);
	printf("%s\n", all_artists);

        cJSON *score = cJSON_GetObjectItemCaseSensitive(release, "score");

        if (cJSON_IsNumber(score)) {
	  printf("  Match: %d%%\n", score->valueint);
        }

        cJSON *id = cJSON_GetObjectItemCaseSensitive(release, "id");

        if (cJSON_IsString(id)) {
	  printf("  ID: %s\n", id->valuestring);
        }
	++amt;
      }
    }
    cJSON_Delete(json);
    if (!got_a_release) {
      printf("No results found!\n");
    }
    printf("What to do? ");
    if (got_a_release)
      printf("Type entry number to select. (Default: 1)\n");

    return result_options_select();
}

int tag_file(TagLib_File *file, TagLib_Tag *tag) {
    //taglib_tag_set_artist(tag, "Hell Razah");
    cJSON *medias = cJSON_GetObjectItemCaseSensitive(album_json, "media");
    if (!cJSON_IsArray(medias))
    return 1;

    cJSON *media = NULL;

    char *track_file = taglib_tag_title(tag);
    if (strlen(track_file) < 1 || strcmp(track_file, "") == 0 ||  strcmp(track_file, " ") == 0)
    track_file = strdup(filename);
    strconvert(track_file);
    printf("Track title is : %s\n", track_file);
    sleep(2);

    cJSON *match_track = NULL;
    float highest_match = 0;

    cJSON_ArrayForEach(media, medias) {
	cJSON *tracks = cJSON_GetObjectItemCaseSensitive(media, "tracks");
	cJSON *track = NULL;
	if (cJSON_IsArray(tracks)) {
	    cJSON_ArrayForEach(track, tracks) {
		int number = get_json_property_int(track, "position");
		printf("  %d. ", number);

		char *title_str = strdup(get_json_property_string(track, "title"));
		printf("%s", title_str);
		strconvert(title_str);

		float match_percent = strcmp(title_str, track_file) == 0 ? 100.0 : str_deep_match(track_file, title_str);

		if (highest_match < match_percent) {
		    highest_match = match_percent;
		    match_track = track;
		}
		free(title_str);
		printf("\n");
		if (match_percent >= 1)
		goto end2;
	    }
	}
    }

    free(track_file);

end2:
    if (match_track != NULL) {
	taglib_property_set(file, "title", get_json_property_string(match_track, "title"));

	taglib_property_set(file, "album", get_json_property_string(album_json, "title"));

	char all_artists[256];
	cJSON *recording = cJSON_GetObjectItemCaseSensitive(match_track, "recording");

	cJSON *artists = cJSON_GetObjectItemCaseSensitive(recording, "artist-credit");
	get_artist_credits(artists, all_artists, false);
	taglib_property_set(file, "artist", all_artists);
	taglib_property_set(file, "artistsort", all_artists);
	get_artist_credits(artists, all_artists, true);
	taglib_property_set(file, "artists", all_artists);

	cJSON *album_artists = cJSON_GetObjectItemCaseSensitive(album_json, "artist-credit");
	get_artist_credits(album_artists, all_artists, false);
	taglib_property_set(file, "albumartist", all_artists);
	taglib_property_set(file, "albumartistsort", all_artists);

	char all_artistid[512];
	get_artist_mbid(artists, all_artistid);
	taglib_property_set(file, "musicbrainz_artistid", all_artistid);

	char position[16];
	snprintf(position, sizeof(position), "%d", get_json_property_int(match_track, "position"));
	taglib_property_set(file, "tracknumber", position);

	long length = get_json_property_int(match_track, "length");
	length /= 1000;
	int mins = length / 60;
	int secs = length - (mins * 60);

	char length_str[32];
	snprintf(length_str, sizeof(length_str), "%d:%02d", mins, secs);

	taglib_property_set(file, "_length", length_str);

	char *release_date = get_json_property_string(recording, "first-release-date");
	taglib_property_set(file, "date", release_date);
	taglib_property_set(file, "originaldate", release_date);
	if (strlen(release_date) >= 5) {
	    char year[5];
	    strncpy(year, release_date, 4);
	    year[4] = '\0';
	    taglib_property_set(file, "originalyear", year);
	}

	taglib_property_set(file, "asin", get_json_property_string(album_json, "asin"));
	taglib_property_set(file, "musicbrainz_recordingid", get_json_property_string(recording, "id"));
	taglib_property_set(file, "releasecountry", get_json_property_string(album_json, "country"));
	taglib_property_set(file, "releasestatus", get_json_property_string(album_json, "status"));

	cJSON *subartist = cJSON_GetObjectItemCaseSensitive(cJSON_GetArrayItem(album_artists, 0), "artist");
	cJSON *genres = cJSON_GetObjectItemCaseSensitive(subartist, "genres");
	char *genre = get_json_property_string(cJSON_GetArrayItem(genres, 0), "name");
	strconvertgenre(genre);
	taglib_property_set(file, "genre", genre);

	cJSON *labelinfo = cJSON_GetObjectItemCaseSensitive(album_json, "label-info");
	taglib_property_set(file, "catalognumber", get_json_property_string(cJSON_GetArrayItem(labelinfo, 0), "catalog-number"));
	cJSON *label = cJSON_GetObjectItemCaseSensitive(cJSON_GetArrayItem(labelinfo, 0), "label");
	taglib_property_set(file, "label", get_json_property_string(label, "name"));

	cJSON *media = cJSON_GetObjectItemCaseSensitive(album_json, "media");

	char total[16];
	snprintf(total, sizeof(total), "%d", get_json_property_int(cJSON_GetArrayItem(media, 0), "track-count"));
	taglib_property_set(file, "totaltracks", total);
	taglib_property_set(file, "media", get_json_property_string(cJSON_GetArrayItem(media, 0), "format"));

	taglib_property_set(file, "musicbrainz_trackid", get_json_property_string(match_track, "id"));

	/*match_track.length = get_json_property_int(track, "length");
	match_track.id = get_json_property_string(track, "id");

        match_track.recording_id = get_json_property_string(recording, "id");
	match_track.release_date = get_json_property_string(recording, "first-release-date");*/
    }
    cJSON_Delete(album_json);
    album_json = NULL;

    if (!taglib_file_save(file))
    fprintf(stderr, "Could not save changes\n");
    printf("Saved changes!\n");

    taglib_tag_free_strings();
    taglib_file_free(file);
    return 0;
}

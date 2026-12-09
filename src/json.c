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
cJSON *releases_json = NULL;

ReleaseOrderInfo releases_order[5];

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

int min(int a, int b) {
  return a > b ? b : a;
}

int levenshteinTwoMatrixRows(const char* str1, const char* str2)
{
  int m = strlen(str1);
  int n = strlen(str2);

  int prevRow[n + 1];
  int currRow[n + 1];

  for (int j = 0; j <= n; j++) {
    prevRow[j] = j;
  }

  for (int i = 1; i <= m; i++) {
    currRow[0] = i;

    for (int j = 1; j <= n; j++) {
      if (str1[i - 1] == str2[j - 1]) {
	currRow[j] = prevRow[j - 1];
      }
      else {
	currRow[j] = 1 + min( currRow[j - 1], min(prevRow[j], prevRow[j - 1]));
      }
    }

    for (int k = 0; k <= n; ++k) {
      prevRow[k] = currRow[k];
    }
  }

  return currRow[n];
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

int get_tags_from_release(int release_num) {
    if (!releases_json) {
      fprintf(stderr, "Invalid JSON response\n");
      return 1;
    }
    cJSON *releases = cJSON_GetObjectItemCaseSensitive(releases_json, "releases");
    if (!cJSON_IsArray(releases))
      return 1;
    char *release_id = NULL;
    int idx = releases_order[release_num - 1].idx;

    cJSON *release = cJSON_GetArrayItem(releases, idx);
    release_id = get_json_property_string(release, "id");

    if (release_id == NULL) {
      printf("Couldn't get ID.\n");
      return 1;
    }

    Memory album_chunk;
    sleep(1);
    if (verbose)
      printf("ID: %s\n", release_id);
    get_album_info_by_id(&album_chunk, release_id);

    album_json = cJSON_ParseWithLength(album_chunk.memory, album_chunk.size);
    if (verbose) {
	char *string = cJSON_Print(album_json);
	printf("\n%s\n", string);
    }
    if (!album_json) {
      fprintf(stderr, "Invalid JSON response\n");
      return 1;
    }
    free(album_chunk.memory);
    return 0;
}

int try_get_album_from_id(char *id) {
  Memory album_chunk;
  sleep(1);
  if (verbose)
    printf("ID: %s\n", id);
  int result = get_album_info_by_id(&album_chunk, id);
  //free(id);
  if (result > 0)
    return result;

  album_json = cJSON_ParseWithLength(album_chunk.memory, album_chunk.size);
  if (verbose) {
    char *string = cJSON_Print(album_json);
    printf("\n%s\n", string);
  }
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

void print_releases() {
    if (releases_json == NULL)
      return;
    size_t amt = 1;
    cJSON *releases = cJSON_GetObjectItemCaseSensitive(releases_json, "releases");

    for (int i = 0; i < 5; ++i ) {
      if (releases_order[i].idx < 0)
	continue;
      cJSON *release = cJSON_GetArrayItem(releases, releases_order[i].idx);
      cJSON *title = cJSON_GetObjectItemCaseSensitive(release, "title");
      cJSON *medias = cJSON_GetObjectItemCaseSensitive(release, "media");
      size_t discs = cJSON_GetArraySize(medias);

      if (!cJSON_IsArray(medias) || discs < 1) {
	if (verbose)
	  printf("Skipping album with no media: %s.\n", title->valuestring);
	continue;
      }

      printf(COLOR_CYAN "%ld)\n" COLOR_RESET, amt);

      if (cJSON_IsString(title)) {
	printf(COLOR_GREEN "  Title:" COLOR_RESET " %s\n", title->valuestring);
      }

      printf(COLOR_GREEN "  Artist(s): " COLOR_RESET);
      cJSON *artists = cJSON_GetObjectItemCaseSensitive(release, "artist-credit");
      char all_artists[256];
      get_artist_credits(artists, all_artists, false);
      printf("%s\n", all_artists);

      if (discs > 1) {
	printf(COLOR_GREEN"  Discs:"COLOR_CYAN" %ld"COLOR_RESET"\n", discs);
	cJSON *media = NULL;
	size_t idx = 0;
	cJSON_ArrayForEach(media, medias) {
	  ++idx;
	  printf(COLOR_BLUE"    %ld."COLOR_GREEN" Track Count:"COLOR_CYAN" %d"COLOR_RESET"\n", idx, get_json_property_int(media, "track-count"));
	}
      } else {
	printf(COLOR_GREEN"  Track Count:"COLOR_CYAN" %d"COLOR_RESET"\n", get_json_property_int(cJSON_GetArrayItem(medias, 0), "track-count"));
      }

      cJSON *score = cJSON_GetObjectItemCaseSensitive(release, "score");

      if (cJSON_IsNumber(score)) {
	printf(COLOR_GREEN "  Match:%s %d%%\n" COLOR_RESET, score->valueint > 50 ? COLOR_YELLOW : COLOR_RED, score->valueint);
      }

      cJSON *id = cJSON_GetObjectItemCaseSensitive(release, "id");

      if (cJSON_IsString(id)) {
	printf(COLOR_GREEN "  ID:" COLOR_BLUE " %s\n" COLOR_RESET, id->valuestring);
      }
      ++amt;
    }
}

int parse_releases_json(Memory *chunk) {
    releases_json = cJSON_ParseWithLength(chunk->memory, chunk->size);
    if (!releases_json) {
      fprintf(stderr, "Invalid JSON response\n");
      return 1;
    }
    cJSON *releases = cJSON_GetObjectItemCaseSensitive(releases_json, "releases");
    bool got_a_release = cJSON_GetArraySize(releases) > 0;
    if (got_a_release) {
      cJSON *release = NULL;

      for (int i = 0; i < 5; ++i) { 
	releases_order[i].difference = -1;
	releases_order[i].idx = -1;
      }

      size_t idx = 0;

      cJSON_ArrayForEach(release, releases) {
	cJSON *medias = cJSON_GetObjectItemCaseSensitive(release, "media");
	size_t discs = cJSON_GetArraySize(medias);

	if (!cJSON_IsArray(medias) || discs < 1) {
	  ++idx;
	  continue;
	}

	int total_tracks = 0;
	if (discs > 1) {
	  cJSON *media = NULL;
	  cJSON_ArrayForEach(media, medias) {
	    total_tracks += get_json_property_int(media, "track-count");
	  }
	} else {
	  total_tracks = get_json_property_int(cJSON_GetArrayItem(medias, 0), "track-count");
	}

	int difference = total_tracks - track_count;
	difference += 100 - get_json_property_int(release, "score");
	if (difference < 0) difference *= -1;
	for (int j = 0; j < 5; ++j) {
	  if (releases_order[j].difference < 0) {
	    releases_order[j].difference = difference;
	    releases_order[j].idx = idx;
	    break;
	  } else if (releases_order[j].difference > difference) {
	    for (int k = 4; k > j; --k) {
	      releases_order[k].difference = releases_order[k - 1].difference;
	      releases_order[k].idx = releases_order[k - 1].idx;
	    }
	    releases_order[j].difference = difference;
	    releases_order[j].idx = idx;
	    break;
	  }

	}
	++idx;
      }
      if (verbose) {
	printf("Difference sort:\n");
	for (int i = 0; i < 5; ++i)
	  printf("diff: %d; idx: %d\n", releases_order[i].difference, releases_order[i].idx);
	printf("\n");
      }

      bool has_idx = false;
      for (int i = 0; i < 5; ++i) {
	if (releases_order[i].idx >= 0) { 
	  has_idx = true;
	  break;
	}
      }
      got_a_release = has_idx;
    }

    if (got_a_release && !quiet)
      print_releases();
    return !got_a_release;
}

char* get_album_cover_url(char* memory, size_t size) {
    cJSON *cover_json = cJSON_ParseWithLength(memory, size);

    cJSON *images = cJSON_GetArrayItem(cJSON_GetObjectItemCaseSensitive(cover_json, "images"), 0);
    cJSON *thumbnails = cJSON_GetObjectItemCaseSensitive(images, "thumbnails");

    char *large = strdup(get_json_property_string(thumbnails, "large"));
    if (strcmp(large, "") != 0)
      return large;
    char *medium = strdup(get_json_property_string(thumbnails, "medium"));
    if (strcmp(medium, "") != 0)
      return medium;
    char *small = strdup(get_json_property_string(thumbnails, "small"));
    if (strcmp(small, "") != 0)
      return small;
    return "";
}

void print_tracklist_and_files(cJSON *medias) {
  if (quiet)
    return;
  cJSON *track = NULL;
  cJSON *media = NULL;
  size_t disc_amt = cJSON_GetArraySize(medias);
  size_t disc_idx = 1;
  cJSON_ArrayForEach(media, medias) {
    cJSON *tracks = cJSON_GetObjectItemCaseSensitive(media, "tracks");
    if (!cJSON_IsArray(tracks))
      continue;
    cJSON_ArrayForEach(track, tracks) {
      int number = get_json_property_int(track, "position");
      if (disc_amt <= 1) {
	printf(COLOR_CYAN"  %02d. "COLOR_RESET, number);
      } else {
	printf(COLOR_CYAN"  %ld.%02d. "COLOR_RESET, disc_idx, number);
      }

      char *title_str = strdup(get_json_property_string(track, "title"));
      printf(COLOR_GREEN"%s"COLOR_RESET, title_str);

      bool got_match = false;
      for (size_t i = 0; i < files.size; ++i) {
	if (files.items[i].track != track)
	  continue;

	char* track_file = strrchr(strdup(files.items[i].filename), '/');
	if (got_match) {
	  for (size_t j = 0; j < strlen(title_str) + 6; ++j)
	    printf(" ");
	} 
	printf(" ->"COLOR_YELLOW"%s "COLOR_BLUE"("COLOR_RESET, track_file);

	float match_percent = files.items[i].match_percent * 100;
	printf("%s%f%%"COLOR_BLUE" match)\n"COLOR_RESET, match_percent >= 75 ? COLOR_GREEN : COLOR_YELLOW, match_percent);
	got_match = true;
      }
      free(title_str);
      if (got_match)
	continue;
      printf(" -> "COLOR_RED"MISSING MATCH!\n"COLOR_RESET);
    }
    printf("\n");
    ++disc_idx;
  }
}

int tag_files_offline() {
  const char* album_cover_dir = custom_album_cover_file;
  int got_album_cover = 1;

  FILE *fh = NULL;
  long size = 0;
  char *data = "";
  if (strcmp(album_cover_dir, "") != 0) {
    fh = fopen(album_cover_dir, "rb");
    if(!fh) {
      fprintf(stderr, "Couldn't read album cover file at %s.\n", album_cover_dir);
      got_album_cover = 1;
    } else {
      fseek(fh, 0L, SEEK_END);
      size = ftell(fh);
      fseek(fh, 0L, SEEK_SET);
      data = (char *)malloc(size);
      if (fread(data, size, 1, fh) < 1) {
	fprintf(stderr, "Couldn't read album cover file at %s.\n", album_cover_dir);
	fclose(fh);
	got_album_cover = 1;
      } else {
	got_album_cover = 0;
      }
    }
  }

  for (size_t i = 0;i < files.size; ++i) {
    TagLib_File *file = files.items[i].file;

    if (override_tags.items != NULL) {
      for (size_t i = 0; i < override_tags.size; i += 2) {
	taglib_property_set(file, override_tags.items[i], override_tags.items[i + 1]);
      }
    }

    if (got_album_cover == 0) {
      TAGLIB_COMPLEX_PROPERTY_PICTURE(props, data, size, "Written by TagLib",
				      "image/jpeg", "Front Cover");
      taglib_complex_property_set(file, "PICTURE", props);
    }

    if (!taglib_file_save(file))
      fprintf(stderr, "Could not save changes\n");
    printf(COLOR_GREEN "Saved changes to" COLOR_YELLOW" %s" COLOR_GREEN"!" COLOR_RESET" \n", files.items[i].filename);
  }
  if (got_album_cover == 0) {
    free(data);
    fclose(fh);
  }

  printf("Saved changes!\n");
  return 0;
}

int tag_files() {
    cJSON *medias = cJSON_GetObjectItemCaseSensitive(album_json, "media");
    size_t discs = cJSON_GetArraySize(medias);

    if (!cJSON_IsArray(medias) || discs < 1) {
      printf("No media found in album!\n");
      cJSON_Delete(album_json);
      album_json = NULL;
      return 2;
    }

    int got_album_cover = get_album_cover ? download_album_cover(get_json_property_string(album_json, "id")) : 1;
    if (strcmp(custom_album_cover_file, "") != 0) got_album_cover = 0;

    if (got_album_cover == 0 && save_album_cover)
      save_album_cover_from_tmp();

    cJSON *media = NULL;
    cJSON *track = NULL;

    for (size_t i = 0; i < files.size; ++i) {
      TagLib_Tag *tag = taglib_file_tag(files.items[i].file);
      TagLib_AudioProperties *audio_properties = taglib_file_audioproperties(files.items[i].file);

      char *track_file = taglib_tag_title(tag);
      if (strlen(track_file) < 1 || strcmp(track_file, "") == 0 ||  strcmp(track_file, " ") == 0 || file_name_only) {
	track_file = strrchr(strdup(files.items[i].filename), '/');
      }
      strconvert(track_file);

      if (verbose)
	printf("\nBegin matching for track with title : %s\n\n", track_file);

      float highest_match = 0;
      size_t disc_idx = 0;

      cJSON_ArrayForEach(media, medias) {
	  cJSON *tracks = cJSON_GetObjectItemCaseSensitive(media, "tracks");
	  if (!cJSON_IsArray(tracks)) {
	      ++disc_idx;
	      continue;
	  }
	  cJSON_ArrayForEach(track, tracks) {
	      char *title_str = strdup(get_json_property_string(track, "title"));
	      strconvert(title_str);

	      if (verbose)
	      printf("Track name: %s\n", title_str);

	      long track_length = get_json_property_int(track, "length");
	      long file_length = taglib_audioproperties_length(audio_properties) * 1000;
	      if (verbose)
	      printf("Track length is %ld, while file length is %ld.\n", track_length, file_length);
	      long diff = track_length - file_length;
	      if (diff < 0)
	      diff *= -1;
	      int len_max = track_length > file_length ? track_length : file_length;
	      float length_percent = (float)(len_max - diff) / (float)len_max;
	      if (verbose)
		printf("Diff comes out to %ld, at %f%%\n", diff, length_percent);

	      float title_percent = 0;
	      if (strcmp(title_str, track_file) == 0)
	      title_percent = 1.0;

	      if (title_percent < 1.0 && !length_only) {
		  int changes = levenshteinTwoMatrixRows(title_str, track_file);
		  if (verbose)
		  printf("\nTook %d levenshtein changes\n", changes);
		  int max = strlen(title_str) > strlen(track_file) ? strlen(title_str) : strlen(track_file);
		  title_percent = (float)(max - changes) / (float)max;
		  if (verbose)
		  printf("largest is %d big, percent comes to %f", max, title_percent);
	      }
	      if (verbose)
	      printf("Title percent at %f%%\n", title_percent);

	      float match_percent = ((length_percent * 3) + (title_percent * title_percent * title_percent)) / 4; // length is a lot more valuable for matching than title. But title grows exponentially the more is matched. 
	      if (length_only)
	      match_percent = length_percent;
	      if (title_only)
	      match_percent = title_percent;

	      if (highest_match < match_percent) {
		  highest_match = match_percent;
		  files.items[i].track = track;
		  files.items[i].match_percent = match_percent;
		  files.items[i].disc_idx = (short)disc_idx;
	      }
	      free(title_str);
	      if (match_percent >= 1) 
	      break;
	  }
	  ++disc_idx;
      }
  }

    print_tracklist_and_files(medias);

    
    if (!quiet) {
      printf(COLOR_PURPLE "What to do?\n" COLOR_RESET);
      int options_select_result = tracklist_options_select(medias);
      while (options_select_result != 0) {
	if (options_select_result == 1)
	  return options_select_result;
	print_tracklist_and_files(medias);
	options_select_result = tracklist_options_select(medias);
      }
    }

    // we need it no longer
    cJSON_Delete(releases_json);
    releases_json = NULL;

    //common properties
    char* album_title = get_json_property_string(album_json, "title");
    char album_artists_str[256];
    cJSON *album_artists = cJSON_GetObjectItemCaseSensitive(album_json, "artist-credit");
    get_artist_credits(album_artists, album_artists_str, false);

    char* asin = get_json_property_string(album_json, "asin");
    char* mb_albumid = get_json_property_string(album_json, "id");
    char* country = get_json_property_string(album_json, "country");
    char* status = get_json_property_string(album_json, "status");
    if (strlen(status) >= 1) {
	status[0] = tolower(status[0]);
    }

    cJSON *labelinfo = cJSON_GetObjectItemCaseSensitive(album_json, "label-info");
    char* catalog_number = get_json_property_string(cJSON_GetArrayItem(labelinfo, 0), "catalog-number");
    cJSON *label = cJSON_GetObjectItemCaseSensitive(cJSON_GetArrayItem(labelinfo, 0), "label");
    char* label_name = get_json_property_string(label, "name");

    cJSON *subartist = cJSON_GetObjectItemCaseSensitive(cJSON_GetArrayItem(album_artists, 0), "artist");
    cJSON *genres = cJSON_GetObjectItemCaseSensitive(subartist, "genres");
    char *genre = get_json_property_string(cJSON_GetArrayItem(genres, 0), "name");
    strconvertgenre(genre);

    char *media_format = get_json_property_string(cJSON_GetArrayItem(medias, 0), "format");
    char total[16];
    snprintf(total, sizeof(total), "%d", get_json_property_int(cJSON_GetArrayItem(medias, 0), "track-count"));

    char total_discs[16];
    snprintf(total_discs, sizeof(total_discs), "%ld", discs);

    const char* album_cover_dir = "/tmp/musicbrainz-cover.jpg";
    if (strcmp(custom_album_cover_file, "") != 0) album_cover_dir = custom_album_cover_file;

    FILE *fh = NULL;
    long size = 0;
    char *data = "";
    if (got_album_cover == 0) {
      fh = fopen(album_cover_dir, "rb");
      if(!fh) {
	fprintf(stderr, "Couldn't read album cover file at %s.\n", album_cover_dir);
	got_album_cover = 1;
      } else {
	fseek(fh, 0L, SEEK_END);
	size = ftell(fh);
	fseek(fh, 0L, SEEK_SET);
	data = (char *)malloc(size);
	if (fread(data, size, 1, fh) < 1) {
	    fprintf(stderr, "Couldn't read album cover file at %s.\n", album_cover_dir);
	    fclose(fh);
	    got_album_cover = 1;
	}
      }
    }

    for (size_t i = 0;i < files.size; ++i) {
      if (verbose)
	printf(COLOR_YELLOW "[%ld/%ld] Started for %s" COLOR_RESET" \n", i + 1, files.size, files.items[i].filename);
      cJSON *match_track = files.items[i].track;
      if (match_track == NULL) {
	if (verbose)
	  printf("  No match so it is skipped\n");
	continue;
      }
      TagLib_File *file = files.items[i].file;

      if (verbose)
	printf("  Got file\n");

      taglib_property_set(file, "title", get_json_property_string(match_track, "title"));
      taglib_property_set(file, "album", album_title);

      char all_artists[256];
      cJSON *recording = cJSON_GetObjectItemCaseSensitive(match_track, "recording");

      cJSON *artists = cJSON_GetObjectItemCaseSensitive(recording, "artist-credit");
      get_artist_credits(artists, all_artists, false);
      taglib_property_set(file, "artist", all_artists);
      taglib_property_set(file, "artistsort", all_artists);
      get_artist_credits(artists, all_artists, true);
      taglib_property_set(file, "artists", all_artists);

      taglib_property_set(file, "albumartist", album_artists_str);
      taglib_property_set(file, "albumartistsort", album_artists_str);

      char all_artistid[512];
      get_artist_mbid(artists, all_artistid);
      taglib_property_set(file, "musicbrainz_artistid", all_artistid);

      char position[16];
      snprintf(position, sizeof(position), "%d", get_json_property_int(match_track, "position"));
      taglib_property_set(file, "tracknumber", position);

      char disc[16];
      snprintf(disc, sizeof(disc), "%d", files.items[i].disc_idx + 1);
      taglib_property_set(file, "discnumber", disc);
      taglib_property_set(file, "totaldiscs", total_discs);

      char track_count[16];
      snprintf(track_count, sizeof(track_count), "%d", cJSON_GetArraySize(cJSON_GetArrayItem(medias, files.items[i].disc_idx)));
      taglib_property_set(file, "totaltracks", total_discs);

      long length = get_json_property_int(match_track, "length");
      length /= 1000;
      int mins = length / 60;
      int secs = length - (mins * 60);

      char length_str[32];
      snprintf(length_str, sizeof(length_str), "%d:%02d", mins, secs);

      taglib_property_set(file, "_length", length_str);

      taglib_property_set(file, "totaltracks", total);
      taglib_property_set(file, "totaldiscs", total_discs);

      char *release_date = get_json_property_string(recording, "first-release-date");
      taglib_property_set(file, "date", release_date);
      taglib_property_set(file, "originaldate", release_date);
      if (strlen(release_date) >= 5) {
	char year[5];
	strncpy(year, release_date, 4);
	year[4] = '\0';
	taglib_property_set(file, "originalyear", year);
      }

      taglib_property_set(file, "asin", asin);
      taglib_property_set(file, "musicbrainz_albumid", mb_albumid);
      taglib_property_set(file, "musicbrainz_recordingid", get_json_property_string(recording, "id"));
      taglib_property_set(file, "releasecountry", country);
      taglib_property_set(file, "releasestatus", status);

      taglib_property_set(file, "genre", genre);
      taglib_property_set(file, "media", media_format);

      taglib_property_set(file, "catalognumber", catalog_number);
      taglib_property_set(file, "label", label_name);

      taglib_property_set(file, "musicbrainz_trackid", get_json_property_string(match_track, "id")); // for some reason this doesn't display in picard. idk why, its in the metadata

      if (got_album_cover == 0) {
	TAGLIB_COMPLEX_PROPERTY_PICTURE(props, data, size, "Written by TagLib",
					"image/jpeg", "Front Cover");
	taglib_complex_property_set(file, "PICTURE", props);
      } 

      if (override_tags.items != NULL) {
	for (size_t i = 0; i < override_tags.size; i += 2) {
	  taglib_property_set(file, override_tags.items[i], override_tags.items[i + 1]);
	}
      }

      if (verbose)
	printf("  Saving file...\n");

      if (!taglib_file_save(file))
	fprintf(stderr, COLOR_RED "[%ld/%ld] Could not save changes to" COLOR_YELLOW" %s" COLOR_RED"!\n" COLOR_RESET, i + 1, files.size, files.items[i].filename);
      else
	printf(COLOR_GREEN "[%ld/%ld] Saved changes to" COLOR_YELLOW" %s" COLOR_GREEN"!" COLOR_RESET" \n", i + 1, files.size, files.items[i].filename);
    }
    if (got_album_cover == 0) {
      free(data);
      fclose(fh);
    }

    printf("Saved all changes!\n");
    return 0;
}

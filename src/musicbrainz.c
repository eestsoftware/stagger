#include <curl/curl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "../include/musicbrainz.h"
#include "../include/json.h"
#include "../include/cli.h"

static size_t write_cb(char *contents, size_t size, size_t nmemb, void *userp)
{
  size_t realsize = size * nmemb;
  struct Memory *mem = (struct Memory *)userp;
 
  char *ptr = realloc(mem->memory, mem->size + realsize + 1);
  if(!ptr) {
    /* out of memory! */
    printf("not enough memory (realloc returned NULL)\n");
    return 0;
  }
 
  mem->memory = ptr;
  memcpy(&mem->memory[mem->size], contents, realsize);
  mem->size += realsize;
  mem->memory[mem->size] = 0;
 
  return realsize;
}

int download_album_cover(const char *mbid)
{
    CURL *curl = curl_easy_init();

    if (!curl)
      return 1;

    if (verbose)
      printf("trying to get cover with id %s\n", mbid);

    char url[512];
    snprintf(url, sizeof(url),
             "https://coverartarchive.org/release/%s",
             mbid);

    Memory chunk = {0};

    chunk.memory = malloc(1);
    if (!chunk.memory) {
      curl_easy_cleanup(curl);
      return -1;
    }
    chunk.size = 0;


    curl_easy_setopt(curl, CURLOPT_URL, url);
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_cb);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, (void*)&chunk);
    curl_easy_setopt(curl, CURLOPT_USERAGENT, "stagger/0.1 (music tagger)");
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 30L);

    CURLcode res = curl_easy_perform(curl);

    long status = 0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &status);

    if (res != CURLE_OK || status != 200) {
        remove("/tmp/musicbrainz-cover");
        fprintf(stderr, "Could not download album cover, status: %ld.\n", status);
	curl_easy_cleanup(curl);
	free(chunk.memory);
        return 1;
    }

    curl_easy_cleanup(curl);
    curl = curl_easy_init();

    if (!curl)
      return 1;

    if (verbose) {
      printf("Got memory chunk sizeof %ld\n", chunk.size);
      printf("%s\n", chunk.memory);
    }
    sleep(1);

    char *cover_url = get_album_cover_url(chunk.memory, chunk.size);
    free(chunk.memory);

    printf("Album cover url at: %s.\n", cover_url);

    FILE *fp = fopen("/tmp/musicbrainz-cover.jpg", "wb");
    if (!fp) {
        curl_easy_cleanup(curl);
        return 1;
    }

    curl_easy_setopt(curl, CURLOPT_URL, cover_url);
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, fp);
    curl_easy_setopt(curl, CURLOPT_USERAGENT, "stagger/0.1 (music tagger)");
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 30L);

    res = curl_easy_perform(curl);

    status = 0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &status);

    fclose(fp);
    curl_easy_cleanup(curl);

    if (res != CURLE_OK || status != 200) {
        remove("/tmp/musicbrainz-cover.jpg");
        fprintf(stderr, "Could not download album cover, status: %ld.\n", status);
        return 1;
    }
    return 0;
}

int musicbrainz_search(Memory *chunk, char *artist, char *title)
{
    CURL *curl;

    CURLcode result = curl_global_init(CURL_GLOBAL_ALL);
    if(result != CURLE_OK)
      return (int)result;

    curl = curl_easy_init();

    if (!curl)
      return 1;

    char *encoded_artist = curl_easy_escape(curl, artist, 0);
    char *encoded_title = curl_easy_escape(curl, title, 0);

    if (!encoded_artist || !encoded_title) {
        curl_free(encoded_artist);
        curl_free(encoded_title);
        curl_easy_cleanup(curl);
        return -1;
    }

    char url[2048];

    snprintf(url, sizeof(url), "https://musicbrainz.org/ws/2/release/" "?query=artist:%s%%20AND%%20release:%s&limit=5&fmt=json",
	     encoded_artist, encoded_title);

    curl_easy_setopt(curl, CURLOPT_URL, url);
    curl_easy_setopt(curl, CURLOPT_USERAGENT, "stagger/0.1 (music tagger)");
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 30L);

    chunk->memory = malloc(1);
    if (!chunk->memory) {
        curl_free(encoded_artist);
        curl_free(encoded_title);
        curl_easy_cleanup(curl);
        return -1;
    }
    chunk->size = 0;
    
    //curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, NULL);
    //curl_easy_setopt(curl, CURLOPT_WRITEDATA, stdout);

    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_cb);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, (void*)chunk);
    result = curl_easy_perform(curl);

    long status = 0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &status);

    if (chunk->size == 83 || status == 503) {
      if (verbose)
	printf("MusicBrainz web server is busy STATUS: %ld. Sleeping 1 and trying again..\n", status);
      sleep(1);
      free(chunk->memory);

      curl_free(encoded_artist);
      curl_free(encoded_title);
      curl_easy_cleanup(curl);

      musicbrainz_search(chunk, artist, title);
      return 1;
    }

    if (verbose)
      printf("Got JSON size of %ld\n", chunk->size);

    curl_free(encoded_artist);
    curl_free(encoded_title);
    curl_easy_cleanup(curl);

    return result == CURLE_OK ? 0 : 1;
}

int get_album_info_by_id(Memory *chunk, char *id)
{
    CURL *curl;

    CURLcode result = curl_global_init(CURL_GLOBAL_ALL);
    if(result != CURLE_OK)
      return (int)result;

    curl = curl_easy_init();

    if (!curl)
      return 1;

    char *encoded_id = curl_easy_escape(curl, id, 0);

    if (!encoded_id) {
        curl_free(encoded_id);
        curl_easy_cleanup(curl);
        return -1;
    }

    char url[2048];

    snprintf(url, sizeof(url), "https://musicbrainz.org/ws/2/release/" "%s?inc=recordings+genres+labels+artists&limit=1&fmt=json",
	     encoded_id);

    curl_easy_setopt(curl, CURLOPT_URL, url);
    curl_easy_setopt(curl, CURLOPT_USERAGENT, "stagger/0.1 (music tagger)");
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 30L);

    chunk->memory = malloc(1);
    if (!chunk->memory) {
      curl_free(encoded_id);
      curl_easy_cleanup(curl);
      return -1;
    }
    chunk->size = 0;
    
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_cb);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, (void*)chunk);
    result = curl_easy_perform(curl);

    long status = 0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &status);

    if (verbose)
      printf("Status: %ld\n", status);

    if (chunk->size == 83 || status == 503) {
      if (verbose)
	printf("MusicBrainz web server is busy STATUS: %ld. Sleeping 1 and trying again..\n", status);
      sleep(1);
      free(chunk->memory);

      curl_free(encoded_id);
      curl_easy_cleanup(curl);
      get_album_info_by_id(chunk, id);
      return 1;
    } else if (status == 400) {
	printf("Invalid MusicBrainz ID.\n");
	free(chunk->memory);

	curl_free(encoded_id);
	curl_easy_cleanup(curl);
	return 1;
    }

    if (verbose)
      printf("Got JSON size of %ld\n", chunk->size);

    curl_free(encoded_id);
    curl_easy_cleanup(curl);

    return result == CURLE_OK ? 0 : 1;
}

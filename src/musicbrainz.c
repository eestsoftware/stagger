#include <curl/curl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "../include/musicbrainz.h"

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
    curl_easy_setopt(curl, CURLOPT_USERAGENT,
        "stagger/1.0 (music tagger)");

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

    if (chunk->size == 83) {
      //printf("MusicBrainz web server is busy. Sleeping 1 and trying again..\n");
      sleep(1);
      free(chunk->memory);

      curl_free(encoded_artist);
      curl_free(encoded_title);
      curl_easy_cleanup(curl);

      musicbrainz_search(chunk, artist, title);
      return 1;
    }

    //printf("Got JSON size of %ld\n", chunk->size);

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
    curl_easy_setopt(curl, CURLOPT_USERAGENT,
        "stagger/1.0 (music tagger)");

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

    if (chunk->size == 83) {
      //printf("MusicBrainz web server is busy. Sleeping 1 and trying again..\n");
      sleep(1);
      free(chunk->memory);

      curl_free(encoded_id);
      curl_easy_cleanup(curl);
      get_album_info_by_id(chunk, id);
      return 1;
    }

    //printf("Got JSON size of %ld\n", chunk->size);

    curl_free(encoded_id);
    curl_easy_cleanup(curl);

    return result == CURLE_OK ? 0 : 1;
}

#ifndef MUSICBRAINZ_H
#define MUSICBRAINZ_H

typedef struct Memory {
  char *memory;
  size_t size;
} Memory;

int download_album_cover(const char *mbid);
int musicbrainz_search(Memory *chunk, char *artist, char *title);
int get_album_info_by_id(Memory *chunk, char *id);

#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../include/cli.h"
#include "../include/json.h"
#include "../include/musicbrainz.h"

char *filename;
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
    printf("E to Enter Search, B to aBort. ");
    //printf("\n");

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

      switch(ch) {
      case 'e':
      case 'E':
	return 1;
	break;
      case 'b':
      case 'B':
	printf("\nAborting.\n");
	return 2;
	break;
      }
      printf("Unrecognized input.\n");
    }
}

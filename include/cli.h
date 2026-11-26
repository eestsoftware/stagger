#ifndef CLI_H
#define CLI_H

extern char *filename;

void get_album_artist_from_input(char **artist, char **album);
void search_album(char *artist, char *album);

int result_options_select(void);

#endif

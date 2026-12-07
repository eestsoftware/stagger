# Stagger

Simple Tagger (STagger) CLI for automatically tagging music using MusicBrainz data, written in C.
<br><br>
Uses TagLib for editing file metadata, so most music formats should be supported (.mp3, .wav, .opus, .m4a, etc.).
<br><br>
Retrieves track metadata, and optionally the album cover, by searching for the album artist and album name with the MusicBrainz API. The result is then parsed with cJSON and applied to your files with TagLib. Manual tag editing is also supported.

Inspired by [Beets](https://beets.io/) and [Picard](https://picard.musicbrainz.org/). Made as a simpler version of Beets, while retaining the usefulness of Picard, and all inside the terminal.

## Installation

Installation is currently only for Linux. No statically compiled executables are available (yet), so you have to compile from source.<br>
Dependencies:
* curl
* libcjson-dev
* libtag-c-dev (f.k.a. taglib)

```console
$ git clone https://github.com/eestsoftware/stagger
$ cd stagger
$ make 
$ sudo make install
```
Then you can run anywhere with `stagger`.

You can specify a make PREFIX to change the installation path (default: /usr/local/bin). For example: `sudo make install PREFIX=~/.local`.

## Usage
Run `stagger` in any terminal.

```console
Usage: stagger [OPTIONS] [FILES]

Options:
   -h, --help                           Print help menu and exit.
   -v, --verbose                        Print verbose output.
   -r, --recursive                      Search directories recursively
   -q, --quiet                          Do not prompt for user input, and always select the default
                                        option when asked.
 Search:
   -a, --artist_override <ARTIST>       Set default artist to search MusicBrainz for, disregarding
                                        file metadata.
   -A, --album_override <ALBUM>         Set default album to search MusicBrainz for, disregarding
                                        file metadata.
   -i, --id_override <ID>               Set MusicBrainz release ID to search for, skipping search
                                        by artist and album.
   -t, --track_override <TRACK-COUNT>   Set total track count of the album, instead of relying on
                                        file amount. (this is used for sorting release output)
 Tag Editing:
   -l, --list_tags                      List all tags in specified files metadata and exit.
   -o, --override_tags <TAG=VALUE;...>  Add manually specified tag override to each file when saving.
                                        Can specify multiple, seperated by semicolon.
   -c, --custom_album_cover <FILEPATH>  Specify custom album cover file to embed.
   -O, --offline                        Don't get tags from MusicBrainz, and don't search for cover
                                        if -g is enabled. Useful with -o, --override_tags and -c,
                                        --custom-album_cover for manual tag editing.
   -g, --get_album_cover                Get album cover from coverartarchive.org, and embed it.
   -s, --save_album_cover               Save album cover next to files when getting it from coverartarchive.org.
 Track Matching:
   -L, --length_only                    Match tracks using ONLY the track length.
   -T, --title_only                     Match tracks using ONLY the track title.
   -F, --file_name_only                 Match track names using the filename, disregarding metadata.

Made by Silenceman (eestsoftware@gmail.com)
Github: https://github.com/eestsoftware/stagger
```

## Examples

### Automatic Tagging

Provide a directory with audio files. If there is corresponding metadata, the album and artist should be identified automatically. If not, you will be prompted for input.

```console
$ stagger ~/music/pinkfloyd-thedarksideofthemoon 
Enter artist name: pink floyd
Enter album name: the dark side of the moon
1)
  Title: A Tribute to Pink Floyd’s Dark Side of the Moon
  Artist(s): E.S.P
  Track Count: 9
  Match: 100%
  ID: c888fbd9-0754-457a-92b1-1c8f6e8b2424
2)
  Title: VSQ Master Series: Pink Floyd’s Dark Side of the Moon
  Artist(s): Vitamin String Quartet
  Track Count: 9
  Match: 98%
  ID: 12ac832a-ffdb-49f2-90c0-9d4c8f828edd
3)
  Title: Dark Side of the Moon
  Artist(s): Pink Floyd
  Track Count: 10
  Match: 73%
  ID: eb8cf4db-003f-49d4-8dbd-fbaa41da8d3d
4)
  Title: Dark Side of the Moon
  Artist(s): Pink Floyd
  Track Count: 9
  Match: 73%
  ID: 1dd9f622-b1f7-41c4-ae20-74fd46bd1b24
What to do?
Selection # (Default: 1), Enter search, use Id, aBort? 
```

If the results don't look right, you can type 'E' to enter search, or manually enter a MusicBrainz ID with 'I'.

```console
> 3
  01. Speak to Me ->/Pink Floyd - Speak to Me (HQ) Lyrics [xCbzkW5wero].opus (70.504868% match)
  02. Breathe ->/Pink Floyd - Breathe (In the Air) (HQ) Lyrics [1G0cQuGyULk].opus (73.318954% match)
  03. On the Run ->/Pink Floyd - On the Run (HQ) Lyrics [J1lOVDectAM].opus (75.248268% match)
  04. Time ->/Pink Floyd - Time (HQ) Lyrics [amnD41wlj7Q].opus (74.344452% match)
  05. The Great Gig in the Sky ->/Pink Floyd - The Great Gig in the Sky (HQ) Lyrics [1jXf-89BU3g].opus (76.133423% match)
  06. Money ->/Pink Floyd - Money (HQ) Lyrics [Sg7zp5GuAIQ].opus (71.393654% match)
  07. Us and Them ->/Pink Floyd - Us and Them (HQ) Lyrics [Ia3lhy8yUOY].opus (73.474396% match)
  08. Any Colour You Like ->/Pink Floyd - Any Colour You Like (HQ) [1vfOQ9g_NFc].opus (78.307816% match)
  09. Brain Damage ->/Pink Floyd - Brain Damage (HQ) Lyrics [ujJvetyK3wk].opus (74.236473% match)
  10. Eclipse ->/Pink Floyd - Eclipse (HQ) Lyrics [WC6FhS6QRBs].opus (72.420776% match)

What to do?
Apply to all, select to Skip, select to Move, Return to release select, aBort? 
```

If manual intervention is required, you can type 'M' to move a file to a different track, or type 'S' to skip it.

```console
> a
Saved changes!
$
```

### Manual Tagging

Manual Tagging is also straightforward, but obviously less convinient and powerful than automatic tagging.

```console
$ stagger --offline --override_tags "artist=Daft Punk;album=Discovery;albumartist=Daft Punk;genre=EDM;date=2001-03-12;STagger=Wuz Here" --custom_album_cover ~/music/favourites/daftpunk-discovery/cover.jpg ~/music/favourites/daftpunk-discovery/
Saved changes!
```

Result can be checked using the -l, --list-tags flag.

```console
$ stagger --list-tags ~/music/favourites/daftpunk-discovery
File: /home/evan/music/favourites/daftpunk-discovery/Voyager.opus.
  ALBUM: Discovery
  ALBUMARTIST: Daft Punk
  ARTIST: Daft Punk
  DATE: 2001-03-12
  GENRE: EDM
  STAGGER: Wuz Here
  TITLE: Voyager

File: /home/evan/music/favourites/daftpunk-discovery/Digital Love.opus.
  ALBUM: Discovery
  ALBUMARTIST: Daft Punk
  ARTIST: Daft Punk
  DATE: 2001-03-12
  GENRE: EDM
  STAGGER: Wuz Here
  TITLE: Digital Love

File: /home/evan/music/favourites/daftpunk-discovery/Something About Us.opus.
  ALBUM: Discovery
  ALBUMARTIST: Daft Punk
  ARTIST: Daft Punk
  DATE: 2001-03-12
  GENRE: EDM
  STAGGER: Wuz Here
  TITLE: Something About Us

File: /home/evan/music/favourites/daftpunk-discovery/Harder, Better, Faster, Stronger.opus.
  ALBUM: Discovery
  ALBUMARTIST: Daft Punk
  ARTIST: Daft Punk
  DATE: 2001-03-12
  GENRE: EDM
  STAGGER: Wuz Here
  TITLE: Harder, Better, Faster, Stronger
.......
```

## Updating

In the source directory:

```console
$ git pull 
$ make clean
$ make
$ sudo make install
```

## Uninstalling

In the source directory:

```console
$ sudo make uninstall
```

From there you are free to delete the source directory.

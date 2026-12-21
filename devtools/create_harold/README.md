# Harold engine data

Run `make harold.dat` from the ScummVM root. Debug builds can load `files/bcb`
directly with Extra Path set to `devtools/create_harold`.

## Blue Chicago Blues translations

Place translations in the game directory or Extra Path. Loose files override
ZIP contents; loose files in Extra Path take priority.

    translations/bcb/<lang>/
        strings.yml
        pcom_buttons.png
        subtitles/

    bcb-translation-<lang>.dat (ZIP)
        strings.yml
        pcom_buttons.png
        subtitles/<lang>/

SRT paths: `mov0001.avi.srt`, `movie_mov0001.avi.srt` or `bcb1/movie/mov0001.avi.srt`.
Subtitles need no `strings.yml`. Missing or empty SRTs show no captions.
Only Original mode uses `all.bin`.

[Button template](pcom_clean.png): three tab states, page buttons (pressed
above normal), the red Under Investigation marker and 29 icon captions in row order.

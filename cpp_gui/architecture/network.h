#pragma once
#include "../../c_core/include/record.h"

bool download_cover(const char *url, const char *filepath);

bool auto_fill_from_itunes(const char *song_title,
                           const char *user_author,
                           char *author,
                           char *album,
                           char *genre,
                           char *duration,
                           char *image_path);
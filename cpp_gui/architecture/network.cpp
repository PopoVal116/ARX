#include "network.h"
#include <curl/curl.h>
#include "cJSON.h"
#include <string>
#include <cstdio>
#include <cstring>

static size_t WriteData(void *ptr, size_t size, size_t nmemb, FILE *stream)
{
    return fwrite(ptr, size, nmemb, stream);
}

bool download_cover(const char *url, const char *filepath)
{
    CURL *curl = curl_easy_init();
    if (!curl)
        return false;

    FILE *fp = fopen(filepath, "wb");
    if (!fp)
    {
        curl_easy_cleanup(curl);
        return false;
    }

    curl_easy_setopt(curl, CURLOPT_URL, url);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteData);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, fp);
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 10L);
    curl_easy_setopt(curl, CURLOPT_USERAGENT, "MusicApp/1.0");

    CURLcode res = curl_easy_perform(curl);
    fclose(fp);
    curl_easy_cleanup(curl);

    return (res == CURLE_OK);
}

static size_t WriteToString(void *ptr, size_t size, size_t nmemb, void *userdata)
{
    std::string *data = (std::string *)userdata;
    if (!data)
        return 0;

    data->append((char *)ptr, size * nmemb);
    return size * nmemb;
}

bool auto_fill_from_itunes(const char *song_title,
                           const char *user_author,
                           char *author, char *album, char *genre,
                           char *duration, char *image_path)
{
    if (!song_title || strlen(song_title) == 0)
        return false;

    if (author)
        author[0] = '\0';
    if (album)
        album[0] = '\0';
    if (genre)
        genre[0] = '\0';
    if (duration)
        duration[0] = '\0';
    if (image_path)
        image_path[0] = '\0';

    CURL *curl = curl_easy_init();
    if (!curl)
        return false;

    char *escaped_title = curl_easy_escape(curl, song_title, 0);
    if (!escaped_title)
    {
        curl_easy_cleanup(curl);
        return false;
    }

    std::string url;
    if (user_author && strlen(user_author) > 0)
    {
        char *escaped_author = curl_easy_escape(curl, user_author, 0);
        url = std::string("https://itunes.apple.com/search?term=") + escaped_title +
              "+" + escaped_author + "&entity=song&limit=1";
        curl_free(escaped_author);
    }
    else
    {
        url = std::string("https://itunes.apple.com/search?term=") + escaped_title +
              "&entity=song&limit=1";
    }
    curl_free(escaped_title);

    std::string response;

    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteToString);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 15L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 0L);
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_NOSIGNAL, 1L);
    curl_easy_setopt(curl, CURLOPT_USERAGENT, "MusicApp/1.0");

    CURLcode res = curl_easy_perform(curl);
    long http_code = 0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &http_code);
    curl_easy_cleanup(curl);

    if (res != CURLE_OK || response.empty() || http_code != 200)
        return false;

    const char *json_start = response.c_str();
    while (*json_start && *json_start != '{' && *json_start != '[')
        json_start++;

    if (*json_start != '{')
        return false;

    cJSON *root = cJSON_Parse(json_start);
    if (!root)
        return false;

    cJSON *results = cJSON_GetObjectItem(root, "results");
    if (!results || !cJSON_IsArray(results) || cJSON_GetArraySize(results) == 0)
    {
        cJSON_Delete(root);
        return false;
    }

    cJSON *item = cJSON_GetArrayItem(results, 0);
    if (!item)
    {
        cJSON_Delete(root);
        return false;
    }

    cJSON *art = cJSON_GetObjectItem(item, "artistName");
    if (art && art->valuestring && author)
    {
        strncpy(author, art->valuestring, 99);
        author[99] = '\0';
    }

    cJSON *coll = cJSON_GetObjectItem(item, "collectionName");
    if (coll && coll->valuestring && album)
    {
        strncpy(album, coll->valuestring, 99);
        album[99] = '\0';
    }

    cJSON *gen = cJSON_GetObjectItem(item, "primaryGenreName");
    if (gen && gen->valuestring && genre)
    {
        strncpy(genre, gen->valuestring, 49);
        genre[49] = '\0';
    }

    cJSON *time = cJSON_GetObjectItem(item, "trackTimeMillis");
    if (time && time->valuedouble > 0 && duration)
    {
        int ms = (int)time->valuedouble;
        snprintf(duration, 20, "%d:%02d", ms / 60000, (ms % 60000) / 1000);
        duration[19] = '\0';
    }

    cJSON *cover = cJSON_GetObjectItem(item, "artworkUrl100");
    if (cover && cover->valuestring && image_path)
    {
        std::string safe_name = song_title;
        for (char &c : safe_name)
        {
            if (c == '/' || c == '\\' || c == ':' || c == '*' || c == '?' ||
                c == '"' || c == '<' || c == '>' || c == '|' || c == ' ')
                c = '_';
        }
        std::string local = "../../covers/auto_" + safe_name + ".jpg";
        download_cover(cover->valuestring, local.c_str());
        strncpy(image_path, local.c_str(), 199);
        image_path[199] = '\0';
    }

    cJSON_Delete(root);
    return true;
}
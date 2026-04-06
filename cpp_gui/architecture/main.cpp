#include "imgui.h"
#include "backends/imgui_impl_sdl2.h"
#include "backends/imgui_impl_opengl3.h"
#include <GL/glew.h>
#include <SDL2/SDL.h>
#include <iostream>
#include <cstring>
#include "network.h"
#include <curl/curl.h>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include "../include/file_handler.h"
#include "../include/sort.h"
#include "../include/binary_search.h"
#include "../include/optimal_tree.h"

using namespace std;

#define MAX_RECORDS 100

enum SortState
{
    SORT_NONE,
    SORT_ASC,
    SORT_DESC
};

struct Texture
{
    unsigned int id;
    int width;
    int height;
    bool loaded;
};

bool loadTextureFromFile(const char *filename, Texture &texture)
{
    int channels;
    unsigned char *image_data = stbi_load(filename, &texture.width, &texture.height, &channels, 4); // загрузка в оп

    if (image_data == NULL)
    {
        cout << "Failed to load image: " << filename << endl;
        texture.loaded = false;
        return false;
    }

    glGenTextures(1, &texture.id);            // generate 1 texture (выделить память в vram)
    glBindTexture(GL_TEXTURE_2D, texture.id); // Активируем текстуру

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); // Плавное масштабирование(уменьшение)

    glTexImage2D(         // из ram в vram
        GL_TEXTURE_2D,    // тип текстуры
        0,                // уровень детализации (0 = основной)
        GL_RGBA,          // внутренний формат хранения
        texture.width,    // ширина
        texture.height,   // высота
        0,                // граница (всегда 0)
        GL_RGBA,          // формат входных данных
        GL_UNSIGNED_BYTE, // тип данных (байты)
        image_data        // данные пикселей
    );

    texture.loaded = true;
    cout << "Loaded texture: " << filename << " (" << texture.width << "x" << texture.height << ")" << endl;
    return true;
}

void sortRecords(Song **song_ptrs, int record_count, SortState state)
{
    cout << "SORT: ";
    if (state == SORT_NONE)
    {
        cout << "NONE" << endl;
    }
    else if (state == SORT_ASC)
    {
        cout << "ASC (by title)" << endl;
        quick_sort_by_title_asc(song_ptrs, 0, record_count - 1);
    }
    else
    {
        cout << "DESC (by title)" << endl;
        quick_sort_by_title_desc(song_ptrs, 0, record_count - 1);
    }
}

void DisplayRecordsTable(Song **song_ptrs, int record_count, int &selected_record, bool &show_photo_window)
{
    if (ImGui::BeginTable("records_table", 5,
                          ImGuiTableFlags_Borders |   // границы
                              ImGuiTableFlags_RowBg | // чередование фона строк
                              ImGuiTableFlags_ScrollY,
                          ImVec2(0, 500)))
    {

        ImGui::TableSetupColumn("Song", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn("Author", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn("Album", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn("Genre", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn("Duration", ImGuiTableColumnFlags_WidthFixed, 80.0f);

        // ЗАГОЛОВКИ
        ImGui::TableNextRow(ImGuiTableRowFlags_Headers);

        ImGui::TableSetColumnIndex(0);
        ImGui::Text("Song");
        ImGui::TableSetColumnIndex(1);
        ImGui::Text("Author");
        ImGui::TableSetColumnIndex(2);
        ImGui::Text("Album");
        ImGui::TableSetColumnIndex(3);
        ImGui::Text("Genre");
        ImGui::TableSetColumnIndex(4);
        ImGui::Text("Duration");

        // Данные
        for (int i = 0; i < record_count; i++)
        {
            ImGui::TableNextRow();

            // Песня - кнопка во всю ячейку
            // Песня - кнопка во всю ячейку с тултипом (картинка при наведении)
            ImGui::TableSetColumnIndex(0);
            ImGui::PushID(i);
            float cell_width = ImGui::GetContentRegionAvail().x;

            // Создаём текстуру для обложки (один раз при первом наведении)
            static Texture hover_texture;
            static int last_hover_index = -1;

            if (ImGui::Button(song_ptrs[i]->song, ImVec2(cell_width, 0)))
            {
                selected_record = i;
                show_photo_window = true;
            }

            if (ImGui::IsItemHovered())
            {
                ImGui::BeginTooltip();

                if (last_hover_index != i)
                {
                    last_hover_index = i;
                    const char *img_path = song_ptrs[i]->image_path;
                    if (strlen(img_path) > 0 && img_path[0] != '\0')
                    {
                        loadTextureFromFile(img_path, hover_texture);
                    }
                }

                if (hover_texture.loaded)
                {
                    float max_width = 200.0f;
                    float scale = max_width / hover_texture.width;
                    float display_width = hover_texture.width * scale;
                    float display_height = hover_texture.height * scale;

                    ImGui::Image((void *)(intptr_t)hover_texture.id,
                                 ImVec2(display_width, display_height));
                }

                ImGui::TextUnformatted(song_ptrs[i]->song);
                ImGui::TextUnformatted(song_ptrs[i]->author);
                ImGui::EndTooltip();
            }

            ImGui::PopID();

            ImGui::TableSetColumnIndex(1);
            ImGui::Text("%s", song_ptrs[i]->author);

            ImGui::TableSetColumnIndex(2);
            ImGui::Text("%s", song_ptrs[i]->album);

            ImGui::TableSetColumnIndex(3);
            ImGui::Text("%s", song_ptrs[i]->genre);

            ImGui::TableSetColumnIndex(4);
            ImGui::Text("%s", song_ptrs[i]->duration);
        }

        ImGui::EndTable();
    }
}

void run_gui(Song records[], int &record_count)
{
    cout << "GUI started" << endl;

    SDL_Init(SDL_INIT_VIDEO);
    SDL_Window *window = SDL_CreateWindow("Music list",
                                          SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                          1400, 900, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);

    SDL_StartTextInput();

    SDL_GLContext gl_context = SDL_GL_CreateContext(window);
    SDL_GL_MakeCurrent(window, gl_context);
    SDL_GL_SetSwapInterval(1);

    glewExperimental = GL_TRUE;
    glewInit();

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::StyleColorsLight();

    ImGui_ImplSDL2_InitForOpenGL(window, gl_context);
    ImGui_ImplOpenGL3_Init("#version 330");

    bool running = true;
    int selected_record = -1;
    bool show_photo_window = false;

    // Переменные:

    // Поиск Binary
    char bin_search_title[100] = "";
    char last_bin_search[100] = "";
    bool show_bin_result = false;
    Song *bin_results[MAX_RECORDS];
    int bin_results_count = 0;

    // Поиск Optimal Tree
    char opt_search_author[100] = "";
    char opt_search_genre[50] = "";
    char last_opt_search[256] = "";
    bool show_opt_result = false;
    Song *opt_results[MAX_RECORDS];
    int opt_results_count = 0;
    ResultCompositeTreeNode *optimal_tree = nullptr;

    // Сортировка
    SortState current_sort = SORT_NONE;

    // Переменные добавления
    bool show_add_window = false;
    char new_author[100] = "";
    char new_song[100] = "";
    char new_album[100] = "";
    char new_genre[50] = "";
    char new_duration[20] = "";
    char new_image_path[200] = "";

    // Массив указателей
    Song **song_ptrs = new Song *[record_count];
    for (int i = 0; i < record_count; i++)
    {
        song_ptrs[i] = &records[i];
    }

    while (running)
    {
        SDL_Event event;
        while (SDL_PollEvent(&event))
        {
            ImGui_ImplSDL2_ProcessEvent(&event);
            if (event.type == SDL_QUIT)
            {
                running = false;
            }
        }

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplSDL2_NewFrame();
        ImGui::NewFrame();

        // Главное окно
        ImGui::Begin("Music Records", nullptr, ImGuiWindowFlags_NoCollapse);

        if (record_count == 0)
        {
            ImGui::Text("No records loaded");
        }
        else
        {
            // Отдельная кнопка над таблицей
            ImGui::Text("Sort by Title:");
            ImGui::SameLine();

            const char *sort_btn;
            if (current_sort == SORT_NONE)
                sort_btn = "NONE";
            else if (current_sort == SORT_ASC)
                sort_btn = "ASC";
            else
                sort_btn = "DESC";

            if (ImGui::Button(sort_btn))
            {
                if (current_sort == SORT_NONE)
                    current_sort = SORT_ASC;
                else if (current_sort == SORT_ASC)
                    current_sort = SORT_DESC;
                else
                    current_sort = SORT_ASC;

                sortRecords(song_ptrs, record_count, current_sort);
            }

            ImGui::Separator();

            // таблица
            DisplayRecordsTable(song_ptrs, record_count, selected_record, show_photo_window);
            ImGui::Text("Total records: %d", record_count);
            ImGui::Dummy(ImVec2(0, 10));
            ImGui::Separator();

            // --------------------------- BINARY SEARCH ----------------------------------------
            ImGui::Text("Binary Search:");
            ImGui::Text("Song:");
            ImGui::SameLine();
            ImGui::InputText("##search", bin_search_title, sizeof(bin_search_title));

            if (ImGui::Button("Find##binary"))
            {
                bin_results_count = 0;
                if (strlen(bin_search_title) > 0)
                {
                    bin_results_count = binary_search_song(records, record_count, bin_search_title, bin_results, MAX_RECORDS);
                    strcpy(last_bin_search, bin_search_title);
                    show_bin_result = true;
                }
                else
                {
                    show_bin_result = false;
                }
            }

            if (show_bin_result && strlen(last_bin_search) > 0)
            {
                if (bin_results_count > 0)
                {
                    ImGui::Text("Search results for '%s':", last_bin_search);

                    float table_height = min((bin_results_count + 1) * 20.0f, 300.0f);

                    if (ImGui::BeginTable("search_results_table", 5,
                                          ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY,
                                          ImVec2(0, table_height)))
                    {

                        ImGui::TableSetupColumn("Song", ImGuiTableColumnFlags_WidthStretch);
                        ImGui::TableSetupColumn("Author", ImGuiTableColumnFlags_WidthStretch);
                        ImGui::TableSetupColumn("Album", ImGuiTableColumnFlags_WidthStretch);
                        ImGui::TableSetupColumn("Genre", ImGuiTableColumnFlags_WidthStretch);
                        ImGui::TableSetupColumn("Duration", ImGuiTableColumnFlags_WidthFixed, 80.0f);

                        ImGui::TableNextRow(ImGuiTableRowFlags_Headers);

                        ImGui::TableSetColumnIndex(0);
                        ImGui::Text("Song");
                        ImGui::TableSetColumnIndex(1);
                        ImGui::Text("Author");
                        ImGui::TableSetColumnIndex(2);
                        ImGui::Text("Album");
                        ImGui::TableSetColumnIndex(3);
                        ImGui::Text("Genre");
                        ImGui::TableSetColumnIndex(4);
                        ImGui::Text("Duration");

                        for (int i = 0; i < bin_results_count; i++)
                        {
                            ImGui::TableNextRow();
                            ImGui::TableSetColumnIndex(0);
                            ImGui::Text("%s", bin_results[i]->song);
                            ImGui::TableSetColumnIndex(1);
                            ImGui::Text("%s", bin_results[i]->author);
                            ImGui::TableSetColumnIndex(2);
                            ImGui::Text("%s", bin_results[i]->album);
                            ImGui::TableSetColumnIndex(3);
                            ImGui::Text("%s", bin_results[i]->genre);
                            ImGui::TableSetColumnIndex(4);
                            ImGui::Text("%s", bin_results[i]->duration);
                        }
                        ImGui::EndTable();
                    }
                    ImGui::Text("Total found: %d", bin_results_count);
                }
                else
                {
                    ImGui::TextColored(ImVec4(1, 0, 0, 1), "No songs found matching '%s'", last_bin_search);
                }
            }
            ImGui::Dummy(ImVec2(0, 10));
            ImGui::Separator();

            // ------------------------- OPTIMAL TREE SEARCH ----------------------------------------
            ImGui::Text("Optimal tree search:");

            ImGui::Text("Author:");
            ImGui::SameLine();
            ImGui::InputText("##search_author", opt_search_author, sizeof(opt_search_author));

            ImGui::Text("Genre: ");
            ImGui::SameLine();
            ImGui::InputText("##search_genre", opt_search_genre, sizeof(opt_search_genre));

            if (ImGui::Button("Find##optimal"))
            {
                opt_results_count = 0;

                if (strlen(opt_search_author) > 0 && strlen(opt_search_genre) > 0)
                {
                    if (!optimal_tree && record_count > 0)
                    {
                        optimal_tree = build_optimal_composite_tree(records, record_count);
                    }
                    opt_results_count = search_by_author_and_genre(optimal_tree, opt_search_author, opt_search_genre, opt_results, MAX_RECORDS);

                    snprintf(last_opt_search, sizeof(last_opt_search), "%s + %s",
                             opt_search_author, opt_search_genre);

                    show_opt_result = true;
                }
                else
                {
                    show_opt_result = false;
                }
            }

            if (show_opt_result && strlen(last_opt_search) > 0)
            {
                if (opt_results_count > 0)
                {
                    ImGui::Text("Search results for '%s':", last_opt_search);

                    float table_height2 = min((opt_results_count + 1) * 20.0f, 300.0f);

                    if (ImGui::BeginTable("search_results_table2", 5,
                                          ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY,
                                          ImVec2(0, table_height2)))
                    {

                        ImGui::TableSetupColumn("Song", ImGuiTableColumnFlags_WidthStretch);
                        ImGui::TableSetupColumn("Author", ImGuiTableColumnFlags_WidthStretch);
                        ImGui::TableSetupColumn("Album", ImGuiTableColumnFlags_WidthStretch);
                        ImGui::TableSetupColumn("Genre", ImGuiTableColumnFlags_WidthStretch);
                        ImGui::TableSetupColumn("Duration", ImGuiTableColumnFlags_WidthFixed, 80.0f);

                        ImGui::TableNextRow(ImGuiTableRowFlags_Headers);

                        ImGui::TableSetColumnIndex(0);
                        ImGui::Text("Song");
                        ImGui::TableSetColumnIndex(1);
                        ImGui::Text("Author");
                        ImGui::TableSetColumnIndex(2);
                        ImGui::Text("Album");
                        ImGui::TableSetColumnIndex(3);
                        ImGui::Text("Genre");
                        ImGui::TableSetColumnIndex(4);
                        ImGui::Text("Duration");

                        for (int i = 0; i < opt_results_count; i++)
                        {
                            ImGui::TableNextRow();
                            ImGui::TableSetColumnIndex(0);
                            ImGui::Text("%s", opt_results[i]->song);
                            ImGui::TableSetColumnIndex(1);
                            ImGui::Text("%s", opt_results[i]->author);
                            ImGui::TableSetColumnIndex(2);
                            ImGui::Text("%s", opt_results[i]->album);
                            ImGui::TableSetColumnIndex(3);
                            ImGui::Text("%s", opt_results[i]->genre);
                            ImGui::TableSetColumnIndex(4);
                            ImGui::Text("%s", opt_results[i]->duration);
                        }
                        ImGui::EndTable();
                    }
                    ImGui::Text("Total found: %d", opt_results_count);
                }
                else
                {
                    ImGui::TextColored(ImVec4(1, 0, 0, 1), "No songs found matching '%s'", last_opt_search);
                }
            }

            // -------------------------------------- ADD NEW SONG --------------------------------
            ImGui::Dummy(ImVec2(0, 10));
            ImGui::Separator();
            ImGui::Dummy(ImVec2(0, 10));

            if (ImGui::Button("Add New Song", ImVec2(200, 30)))
            {
                show_add_window = true;
                new_author[0] = '\0';
                new_song[0] = '\0';
                new_album[0] = '\0';
                new_genre[0] = '\0';
                new_duration[0] = '\0';
                new_image_path[0] = '\0';
            }

            // Add Song Window
            if (show_add_window)
            {
                ImGui::Begin("Add New Song", &show_add_window, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoCollapse);

                ImGui::Text("Enter record details:");
                ImGui::Separator();

                ImGui::InputText("Song", new_song, sizeof(new_song));
                ImGui::InputText("Author", new_author, sizeof(new_author));

                if (ImGui::Button("Auto-fill from Internet", ImVec2(250, 30)))
                {
                    if (strlen(new_song) > 2)
                    {
                        memset(new_author, 0, sizeof(new_author));
                        memset(new_album, 0, sizeof(new_album));
                        memset(new_genre, 0, sizeof(new_genre));
                        memset(new_duration, 0, sizeof(new_duration));
                        memset(new_image_path, 0, sizeof(new_image_path));

                        bool success = auto_fill_from_itunes(new_song, new_author, new_author, new_album, new_genre, new_duration, new_image_path);

                        if (success)
                        {
                            ImGui::OpenPopup("Success");
                        }
                        else
                        {
                            ImGui::OpenPopup("Not Found");
                        }
                    }
                    else
                    {
                        ImGui::OpenPopup("Not Found");
                    }
                }

                ImGui::InputText("Album", new_album, sizeof(new_album));
                ImGui::InputText("Genre", new_genre, sizeof(new_genre));
                ImGui::InputText("Duration", new_duration, sizeof(new_duration));

                ImGui::Separator();

                if (ImGui::Button("Save", ImVec2(120, 0)))
                {
                    Song new_record = {};

                    strncpy(new_record.author, new_author, 99);
                    strncpy(new_record.song, new_song, 99);
                    strncpy(new_record.album, new_album, 99);
                    strncpy(new_record.genre, new_genre, 49);
                    strncpy(new_record.duration, new_duration, 19);

                    if (strlen(new_image_path) > 0)
                        strncpy(new_record.image_path, new_image_path, 199);
                    else
                        strcpy(new_record.image_path, "../../covers/default.png");

                    if (record_count < MAX_RECORDS)
                    {
                        records[record_count] = new_record;
                        record_count++;

                        delete[] song_ptrs;
                        song_ptrs = new Song *[record_count];
                        for (int i = 0; i < record_count; i++)
                        {
                            song_ptrs[i] = &records[i];
                        }

                        save_database("../../data/music_db.dat", records, record_count);

                        if (optimal_tree)
                        {
                            free_optimal_composite_tree(optimal_tree);
                            optimal_tree = nullptr;
                        }
                    }

                    show_add_window = false;
                }

                ImGui::SameLine();

                if (ImGui::Button("Cancel", ImVec2(120, 0)))
                {
                    show_add_window = false;
                }

                if (ImGui::BeginPopupModal("Success", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
                {
                    ImGui::Text("Successfully filled from iTunes!");
                    if (ImGui::Button("OK"))
                        ImGui::CloseCurrentPopup();
                    ImGui::EndPopup();
                }
                if (ImGui::BeginPopupModal("Not Found", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
                {
                    ImGui::Text("Could not find the track with this title.");
                    if (ImGui::Button("OK"))
                        ImGui::CloseCurrentPopup();
                    ImGui::EndPopup();
                }

                ImGui::End();
            }
        }

        ImGui::End();

        // Рендер
        ImGui::Render();
        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        SDL_GL_SwapWindow(window);
    }

    if (optimal_tree)
    {
        free_optimal_composite_tree(optimal_tree);
    }

    delete[] song_ptrs;

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL2_Shutdown();
    ImGui::DestroyContext();
    SDL_StopTextInput();
    SDL_GL_DeleteContext(gl_context);
    SDL_DestroyWindow(window);
    SDL_Quit();

    cout << "GUI finished" << endl;
}

int main()
{
    curl_global_init(CURL_GLOBAL_DEFAULT);
    Song songs[MAX_RECORDS];
    int songs_count = 0;

    const char *db_path = "../../data/music_db.dat";

    int loaded_count = load_database(db_path, songs, MAX_RECORDS);

    if (loaded_count > 0)
    {
        songs_count = loaded_count;
    }
    else
    {
        cout << "Error: failed to load database" << endl;
    }

    run_gui(songs, songs_count);
    curl_global_cleanup();

    return 0;
}
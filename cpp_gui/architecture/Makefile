CXX = g++
CXXFLAGS = -std=c++11 -Iimgui -Iimgui/backends -I/usr/include/SDL2 -I../../c_core/include
LIBS = -lcurl -lssl -lcrypto -lSDL2 -lSDL2_image -lpthread

LDFLAGS = -L../../c_core/build -lcore

IMGUI_SOURCES = imgui/imgui.cpp \
                imgui/imgui_draw.cpp \
                imgui/imgui_tables.cpp \
                imgui/imgui_widgets.cpp \
                imgui/backends/imgui_impl_sdl2.cpp \
                imgui/backends/imgui_impl_sdlrenderer2.cpp

SOURCES = main.cpp network.cpp cJSON.c

all: arh_gui

arh_gui: $(SOURCES) $(IMGUI_SOURCES)
	$(CXX) $(CXXFLAGS) $(SOURCES) $(IMGUI_SOURCES) -o $@ $(LDFLAGS) $(LIBS)

clean:
	rm -f arh_gui

run: arh_gui
	./arh_gui
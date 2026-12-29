# Samuel, o Destruidor de Asteroides
#
#   make          compila para o sistema em uso
#   make run      compila e abre o jogo
#   make clean    apaga o que foi compilado
#
# Antes da primeira compilação:
#   macOS    xcode-select --install && brew install glfw
#   Ubuntu   sudo apt-get install build-essential libgl-dev libx11-dev \
#            libxrandr-dev libxinerama-dev libxcursor-dev libxxf86vm-dev

## =========================
## Sistema
## =========================

UNAME := $(shell uname -s)

ifeq ($(UNAME),Darwin)
    SO   := macOS
    LIBS := -framework OpenGL -L$(shell brew --prefix)/lib -lglfw
else ifeq ($(UNAME),Linux)
    SO   := Linux
    LIBS := lib-linux/libglfw3.a -lrt -lm -ldl -lX11 -lpthread -lXrandr -lXinerama -lXxf86vm -lXcursor
else
    $(error Sistema "$(UNAME)" sem suporte neste Makefile)
endif

## =========================
## Compilação
## =========================

CPPFLAGS := -Iinclude -MMD -MP
CXXFLAGS := -std=c++11 -Wall -Wno-unused-function -g
CFLAGS   := -g

PROGRAMA := bin/$(SO)/main
FONTES   := $(wildcard src/*.cpp src/*.c)
OBJETOS  := $(patsubst src/%,obj/$(SO)/%.o,$(FONTES))

all: $(PROGRAMA)

$(PROGRAMA): $(OBJETOS)
	@mkdir -p $(@D)
	$(CXX) -o $@ $^ $(LIBS)

obj/$(SO)/%.cpp.o: src/%.cpp
	@mkdir -p $(@D)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c -o $@ $<

obj/$(SO)/%.c.o: src/%.c
	@mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c -o $@ $<

# Dependências geradas pelo compilador (-MMD): mudar um .h recompila quem o usa
-include $(OBJETOS:.o=.d)

# O jogo procura data/ e src/*.glsl a partir de bin/<sistema>/
run: $(PROGRAMA)
	cd $(dir $(PROGRAMA)) && ./main

clean:
	rm -rf bin/$(SO) obj/$(SO)

.PHONY: all run clean
.DELETE_ON_ERROR:

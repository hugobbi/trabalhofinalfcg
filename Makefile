# Samuel, o Destruidor de Asteroides
#
#   make          compila para o sistema em uso
#   make run      compila e abre o jogo
#   make teste    testa o que não depende de janela
#   make checa    confere estilo, avisos do compilador e erros de memória
#   make clean    apaga o que foi compilado
#
#   make tarball         empacota o último commit em dist/
#   make tarball-teste   empacota, extrai em outra pasta e compila lá
#   make tag V=0.0.0.2   marca a versão (precisa estar no CHANGELOG)
#   make release         tarball de uma versão marcada
#
# Antes da primeira compilação:
#   macOS    xcode-select --install && brew install glfw
#   Debian   sudo apt install build-essential libgl-dev libx11-dev \
#            libxrandr-dev libxinerama-dev libxcursor-dev libxxf86vm-dev
#   Fedora   sudo dnf install gcc-c++ make mesa-libGL-devel libX11-devel \
#            libXrandr-devel libXinerama-devel libXcursor-devel \
#            libXxf86vm-devel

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
CXXFLAGS := -std=c++11 -Wall -Wno-unused-function -Wno-missing-braces -O2 -g
CFLAGS   := -O2 -g

PROGRAMA := bin/$(SO)/main
FONTES   := $(wildcard src/*.cpp src/*.c)
OBJETOS  := $(patsubst src/%,obj/$(SO)/%.o,$(FONTES))

all: $(PROGRAMA)

$(PROGRAMA): $(OBJETOS)
	@mkdir -p $(@D)
	$(CXX) -o $@ $^ $(LIBS)

obj/$(SO)/%.cpp.o: src/%.cpp Makefile
	@mkdir -p $(@D)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c -o $@ $<

obj/$(SO)/%.c.o: src/%.c Makefile
	@mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c -o $@ $<

# A versão que aparece na tela é a primeira do CHANGELOG
VERSAO := $(shell awk '/^versao /{print $$2; exit}' CHANGELOG)
obj/$(SO)/hud.cpp.o: CPPFLAGS += -DGAME_VERSION='"$(VERSAO)"'
obj/$(SO)/hud.cpp.o: CHANGELOG

# Dependências geradas pelo compilador (-MMD): mudar um .h recompila quem o usa
-include $(OBJETOS:.o=.d)

run: $(PROGRAMA)
	./$(PROGRAMA)

# Os testes usam só os arquivos que não dependem de janela nem de OpenGL
FONTES_TESTES := $(wildcard testes/*.cpp)
SEM_JANELA    := $(addprefix src/,collisions.cpp files.cpp game.cpp models.cpp record.cpp scene.cpp settings.cpp threats.cpp tiny_obj_loader.cpp)

teste: obj/$(SO)/testes
	./$<

obj/$(SO)/testes: $(FONTES_TESTES) $(SEM_JANELA:src/%=obj/$(SO)/%.o) testes/confere.h
	$(CXX) -Iinclude $(CXXFLAGS) -o $@ $(filter-out %.h,$^)

## =========================
## Verificação
## =========================

NOSSOS := $(filter-out src/miniaudio.cpp src/stb_image.cpp src/tiny_obj_loader.cpp,$(wildcard src/*.cpp)) $(FONTES_TESTES)

# Cabeçalhos das bibliotecas: não respondemos pelos avisos deles
DE_FORA := ^include/(GLFW|KHR|glad|glm)/|^include/(dejavufont|miniaudio|stb_image|tiny_obj_loader)\.h

checa: checa-estilo checa-avisos checa-memoria
	@echo "OK: estilo, avisos e memória"

checa-estilo:
	@python3 testes/estilo.py

# Mais avisos que na compilação normal, e nenhum é aceito nos nossos arquivos
checa-avisos:
	@mkdir -p obj/$(SO)
	@for fonte in $(NOSSOS); do \
		$(CXX) -Iinclude $(CXXFLAGS) -Wextra -Wshadow -fsyntax-only $$fonte; \
	done > obj/$(SO)/avisos.txt 2>&1; true
	@! grep -E 'warning:|error:' obj/$(SO)/avisos.txt | grep -vE '$(DE_FORA)'
	@echo "Avisos: $(words $(NOSSOS)) arquivos, nenhum aviso"

# Os mesmos testes, parando no primeiro acesso inválido à memória. _GLIBCXX_DEBUG
# faz a biblioteca padrão do Linux conferir também os iteradores.
checa-memoria:
	@mkdir -p obj/$(SO)
	@$(CXX) -Iinclude $(CXXFLAGS) -D_GLIBCXX_DEBUG -fsanitize=address,undefined -fno-sanitize-recover=all \
		-o obj/$(SO)/testes-memoria $(FONTES_TESTES) $(SEM_JANELA)
	@./obj/$(SO)/testes-memoria

clean:
	rm -rf bin/$(SO) obj/$(SO)

## =========================
## Pacotes e versões
## =========================

NOME         := trabalhofinalfcg
TARBALL_REF  ?= HEAD
TARBALL_NOME  = $(NOME)-$(shell git describe --tags --always $(TARBALL_REF) | sed 's/^v//')
TARBALL       = dist/$(TARBALL_NOME).tar.gz

# Só entra o que está commitado. Para empacotar uma versão antiga:
#   make tarball TARBALL_REF=v0.0.0.2
tarball:
	@test -z "$$(git status --porcelain)" || echo "Aviso: alterações não commitadas ficam fora do tarball."
	@mkdir -p dist
	@git archive --format=tar.gz --prefix=$(TARBALL_NOME)/ -o $(TARBALL) $(TARBALL_REF)
	@echo "Tarball gerado: $(TARBALL) ($$(tar -tzf $(TARBALL) | grep -vc '/$$') arquivos)"

# Confirma que o tarball basta para compilar e passar nos testes
tarball-teste: tarball
	@pasta=$$(mktemp -d) \
		&& tar -xzf $(TARBALL) -C $$pasta \
		&& $(MAKE) -C $$pasta/$(TARBALL_NOME) all teste \
		&& rm -rf $$pasta \
		&& echo "OK: o jogo compila a partir de $(TARBALL)"

# Cria a tag da versão. Exige tudo commitado e a linha "versao X - ..." no CHANGELOG
tag:
	@test -n "$(V)" || { echo "Uso: make tag V=0.0.0.2"; exit 1; }
	@test -z "$$(git status --porcelain)" || { echo "Erro: há alterações não commitadas."; exit 1; }
	@grep -qF 'versao $(V) -' CHANGELOG || { echo "Erro: CHANGELOG não tem a entrada \"versao $(V) - ...\"."; exit 1; }
	git tag -a v$(V) -m "Release $(V)"
	@echo "Tag v$(V) criada. Agora rode: make release"

release:
	@git describe --tags --exact-match HEAD >/dev/null 2>&1 || { echo "Erro: HEAD não tem tag. Rode antes: make tag V=x.y.z.w"; exit 1; }
	@$(MAKE) --no-print-directory tarball

.PHONY: all run teste checa checa-estilo checa-avisos checa-memoria clean tarball tarball-teste tag release
.DELETE_ON_ERROR:

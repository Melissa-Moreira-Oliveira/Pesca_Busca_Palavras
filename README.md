# Bem vindo ao nosso caça-palavras !

## Caso for rodar o projeto no Window
Usar o comando abaixo:

    wsl --install -d Ubuntu

Esse comando configura e instala o WSL no Windows, escolhendo a distro (distribuição) Ubuntu.
Não é necessário caso esteja usando Linux.

## Fazer os passos a seguir usando Linux ou WSL

## Atualizar o sistema 
Para atualizar a lista de pacotes, e pacotes instalados.

    sudo apt update

    sudo apt upgrade

## Instalar dependências

    sudo apt install libfltk1.3-dev

    sudo apt install libxlsxwriter-dev

    sudo apt install g++

## Navegar ao local onde a pasta foi instalada(raíz do projeto) 

    cd ~/onde_pasta_foi_instalada

## Configuração e build do projeto

    cmake -B build -S . -DCMAKE_BUILD_TYPE=Release

    cmake --build build

## Executar o programa

    ./build/untitled

## Anotações
libxlsxwriter é a biblioteca que permitiu criar arquivos **.xlsx** (Excel) a partir de C/C++ nesse projeto.
FLTK é a biblioteca que permitiu criar a interface gráfica do projeto.
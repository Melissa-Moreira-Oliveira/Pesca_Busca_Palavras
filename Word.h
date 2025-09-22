//
// Created by Windows on 15/09/2025.
//

#ifndef UNTITLED_WORD_H
#define UNTITLED_WORD_H
#include <string>
#include <utility>

enum direction {
    under, //baixo
    above, //cima
    right, //direita
    left, //esquerda
    // também pode haver direita/cima, etc
    right_above, //direita/cima
    right_under, //direita/baixo
    left_above, //esquerda/cima
    left_under, //esquerda/baixo
    none // não encontrada
};

class Word {
    std::string word;// a palavra que queremos encontrar
    std::pair<int, int> position = {-1, -1}; // posição da palavra no arquivo (linha, coluna) onde foi encontrada, é inicializada como não encontrada
    direction dir = none; // direção da palavra, é inicializada como não encontrada
    bool found = false; // se a palavra foi encontrada ou não
public:
    // faremos um vetor de palavras, então a única informação inicial que temos é a palavra, logo o construtor só recebe a palavra
    explicit Word (const std::string &w) : word(w) {}// é ok pois na declaração já inicializamos position, dir e found

    void setWord(const std::string &w) { word = w; } // define a palavra
    std::string getWord() const { return word; } // retorna a palavra

    void setPosition(int line, int col) { position = {line, col}; }
    std::pair<int, int> getPosition() const { return position; }

    void setDirection(direction d) { dir = d; }
    direction getDirection() const { return dir; }

    void setFound(bool f) { found = f; }
    bool isFound() const { return found; }

};


#endif //UNTITLED_WORD_H
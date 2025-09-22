//
// Created by Windows on 15/09/2025.
//

#ifndef UNTITLED_TEXTFILE_H
#define UNTITLED_TEXTFILE_H

#include "Word.h"
#include <vector>
#include <fstream>
#include <sstream>
#include <unistd.h>
#include <sys/wait.h>
#include <algorithm>
#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <semaphore.h>
#include <cstring>
#include <cctype>
#include <xlsxwriter.h>

// Classe principal para processar arquivos de caça-palavras
class TextFile {
private:
    std::string originalFile;
    std::string outputFile;
    std::vector<Word> words;
    std::vector<std::vector<char>> matrix;
    std::fstream fs;

    // Busca palavras em uma direção específica usando memória compartilhada
    void searchInDirectionShared(direction dir, char* shared_matrix, Word* shared_words,
                                int rows, int cols, int wordCount, sem_t* sem)
    {
        for (int i = 0; i < rows; i++) {
            for (int j = 0; j < cols; j++) {
                for (int w = 0; w < wordCount; w++) {
                    sem_wait(sem);
                    bool alreadyFound = shared_words[w].isFound();
                    sem_post(sem);

                    if (alreadyFound) {
                        continue;
                    }

                    std::string wordStr = shared_words[w].getWord();

                    if (!canSearchInDirectionShared(i, j, wordStr.length(), dir, rows, cols)){
                        continue;
                    }

                    if (!searchWordFromPositionShared(i, j, wordStr, dir, shared_matrix, rows, cols)) {
                        continue;
                    }

                    sem_wait(sem);
                    if (shared_words[w].isFound()) {
                        continue; // Fixed: Added missing semicolon
                    }

                    shared_words[w].setPosition(i, j);
                    shared_words[w].setDirection(dir);
                    shared_words[w].setFound(true);

                    sem_post(sem);
                }
            }
        }
    }

    // Verifica se é possível buscar uma palavra em determinada direção
    bool canSearchInDirectionShared(int row, int col, int wordLength, direction dir, int rows, int cols) {
        switch (dir) {
            case under: return row + wordLength <= rows;
            case above: return row - wordLength + 1 >= 0;
            case right: return col + wordLength <= cols;
            case left: return col - wordLength + 1 >= 0;
            case right_above: return (col + wordLength <= cols) && (row - wordLength + 1 >= 0);
            case right_under: return (col + wordLength <= cols) && (row + wordLength <= rows);
            case left_above: return (col - wordLength + 1 >= 0) && (row - wordLength + 1 >= 0);
            case left_under: return (col - wordLength + 1 >= 0) && (row + wordLength <= rows);
            default: return false;
        }
    }

    // Busca uma palavra específica a partir de uma posição na matriz
    bool searchWordFromPositionShared(int startRow, int startCol, const std::string& word, direction dir,
                                     char* shared_matrix, int rows, int cols) {
        int deltaRow = 0, deltaCol = 0;

        switch (dir) {
            case under: deltaRow = 1; break;
            case above: deltaRow = -1; break;
            case right: deltaCol = 1; break;
            case left: deltaCol = -1; break;
            case right_above: deltaRow = -1; deltaCol = 1; break;
            case right_under: deltaRow = 1; deltaCol = 1; break;
            case left_above: deltaRow = -1; deltaCol = -1; break;
            case left_under: deltaRow = 1; deltaCol = -1; break;
            default: return false;
        }

        for (size_t i = 0; i < word.length(); i++) {
            int currentRow = startRow + i * deltaRow;
            int currentCol = startCol + i * deltaCol;

            if (currentRow < 0 || currentRow >= rows || currentCol < 0 || currentCol >= cols) {
                return false;
            }

            char matrixChar = shared_matrix[currentRow * cols + currentCol];
            if (std::toupper(matrixChar) != std::toupper(word[i])) {
                return false;
            }
        }
        return true;
    }

    // Converte enum de direção para string em português
    std::string directionToString(direction dir) { // retorn a string com a direcao do enum de direcao
        switch (dir) {
            case under: return "Baixo";
            case above: return "Cima";
            case right: return "Direita";
            case left: return "Esquerda";
            case right_above: return "Direita/Cima";
            case right_under: return "Direita/Baixo";
            case left_above: return "Esquerda/Cima";
            case left_under: return "Esquerda/Baixo";
            case none: return "Não encontrada";
            default: return "Desconhecida";
        }
    }

public:
    // Define o arquivo de entrada e carrega matriz e palavras
    void setOriginalFile(const std::string &path) {
        fs.open(path, std::ios::in);
        if (!fs.is_open()) {
            throw std::runtime_error("Arquivo não pode ser aberto em: " + path);
        }

        matrix.clear();
        words.clear();
        originalFile.clear();

        std::string firstLine;
        std::getline(fs, firstLine);

        std::istringstream iss(firstLine);
        int rows, cols;
        iss >> rows >> cols;

        // Carrega a matriz de caracteres do arquivo
        for (int i = 0; i < rows; i++) {
            std::string row;
            std::getline(fs, row);
            std::vector<char> matrixRow;

            for (char ch : row) {
                if (ch != ' ' && ch != '\t' && ch != '\r' && ch != '\n') {
                    matrixRow.push_back(std::toupper(ch));
                }
            }

            while (matrixRow.size() < cols) {
                matrixRow.push_back(' ');
            }
            if (matrixRow.size() > cols) {
                matrixRow.resize(cols);
            }

            matrix.push_back(matrixRow);
            originalFile += row + "\n";
        }

        // Carrega as palavras a serem buscadas
        std::string wordLine;
        while (std::getline(fs, wordLine)) {
            wordLine.erase(0, wordLine.find_first_not_of(" \t\r\n"));
            wordLine.erase(wordLine.find_last_not_of(" \t\r\n") + 1);

            if (!wordLine.empty()) {
                std::transform(wordLine.begin(), wordLine.end(), wordLine.begin(), ::toupper);
                words.emplace_back(wordLine);
            }
        }

        fs.close();
    }

    // Define o caminho do arquivo de saída
    void setOutputFile(const std::string &path) {
        outputFile = path;
    }


    // Função placeholder para destacar palavras encontradas (não implementada)
    void highLightFoundWordsInMatrix(std::vector<std::vector<char>> m, std::ofstream &outFile){}

    // Gera arquivo Excel com matriz destacada e tabela de resultados
    void generateXLSXOutput() {
        std::string xlsxPath = outputFile;

        // Remove qualquer esquema file:// se presente
        if (xlsxPath.length() >= 7 && xlsxPath.substr(0, 7) == "file://") {
            xlsxPath = xlsxPath.substr(7);
        }

        // Garante extensão .xlsx
        if (xlsxPath.length() < 5 || xlsxPath.substr(xlsxPath.length() - 5) != ".xlsx") {
            if (xlsxPath.find('.') != std::string::npos) {
                xlsxPath = xlsxPath.substr(0, xlsxPath.find_last_of('.'));
            }
            xlsxPath += ".xlsx";
        }

        // Cria pasta de trabalho e planilha
        lxw_workbook *workbook = workbook_new(xlsxPath.c_str());
        if (!workbook) {
            throw std::runtime_error("Nao foi possivel criar o arquivo XLSX: " + xlsxPath);
        }

        lxw_worksheet *worksheet = workbook_add_worksheet(workbook, "Word Search Results");

        // Cria formatos para células
        lxw_format *yellow_format = workbook_add_format(workbook);
        format_set_bg_color(yellow_format, LXW_COLOR_YELLOW);
        format_set_align(yellow_format, LXW_ALIGN_CENTER);
        format_set_font_name(yellow_format, "Courier New");

        lxw_format *normal_format = workbook_add_format(workbook);
        format_set_align(normal_format, LXW_ALIGN_CENTER);
        format_set_font_name(normal_format, "Courier New");

        lxw_format *header_format = workbook_add_format(workbook);
        format_set_bold(header_format);
        format_set_align(header_format, LXW_ALIGN_CENTER);
        format_set_bg_color(header_format, LXW_COLOR_GRAY);

        // Cria matriz para rastrear posições destacadas
        std::vector<std::vector<bool>> highlighted(matrix.size(),
            std::vector<bool>(matrix[0].size(), false));

        // Marca todas as posições das palavras encontradas como destacadas
        for (const auto& word : words) {
            if (word.isFound()) {
                int startRow = word.getPosition().first;
                int startCol = word.getPosition().second;
                std::string wordStr = word.getWord();
                direction dir = word.getDirection();

                int deltaRow = 0, deltaCol = 0;
                switch (dir) {
                    case under: deltaRow = 1; break;
                    case above: deltaRow = -1; break;
                    case right: deltaCol = 1; break;
                    case left: deltaCol = -1; break;
                    case right_above: deltaRow = -1; deltaCol = 1; break;
                    case right_under: deltaRow = 1; deltaCol = 1; break;
                    case left_above: deltaRow = -1; deltaCol = -1; break;
                    case left_under: deltaRow = 1; deltaCol = -1; break;
                    default: break;
                }

                // Marca cada posição de caractere da palavra como destacada
                for (size_t i = 0; i < wordStr.length(); i++) {
                    int currentRow = startRow + i * deltaRow;
                    int currentCol = startCol + i * deltaCol;

                    if (currentRow >= 0 && currentRow < matrix.size() &&
                        currentCol >= 0 && currentCol < matrix[0].size()) {
                        highlighted[currentRow][currentCol] = true;
                    }
                }
            }
        }

        // Escreve a matriz no Excel com destaque
        for (size_t i = 0; i < matrix.size(); i++) {
            for (size_t j = 0; j < matrix[i].size(); j++) {
                std::string cellValue(1, matrix[i][j]);

                if (highlighted[i][j]) {
                    worksheet_write_string(worksheet, i, j, cellValue.c_str(), yellow_format);
                } else {
                    worksheet_write_string(worksheet, i, j, cellValue.c_str(), normal_format);
                }
            }
        }

        // Pula 2 linhas após a matriz e adiciona tabela de resultados
        int tableStartRow = matrix.size() + 2;

        // Escreve cabeçalhos da tabela
        worksheet_write_string(worksheet, tableStartRow, 0, "Word", header_format);
        worksheet_write_string(worksheet, tableStartRow, 1, "Row", header_format);
        worksheet_write_string(worksheet, tableStartRow, 2, "Column", header_format);
        worksheet_write_string(worksheet, tableStartRow, 3, "Found", header_format);
        worksheet_write_string(worksheet, tableStartRow, 4, "Direction", header_format);

        // Escreve resultados da busca de palavras
        for (size_t i = 0; i < words.size(); i++) {
            int currentRow = tableStartRow + 1 + i;

            // Palavra
            worksheet_write_string(worksheet, currentRow, 0, words[i].getWord().c_str(), nullptr);

            // Posição
            if (words[i].isFound()) {
                worksheet_write_number(worksheet, currentRow, 1, words[i].getPosition().first, nullptr);
                worksheet_write_number(worksheet, currentRow, 2, words[i].getPosition().second, nullptr);
            } else {
                worksheet_write_number(worksheet, currentRow, 1, -1, nullptr);
                worksheet_write_number(worksheet, currentRow, 2, -1, nullptr);
            }

            // Status de encontrada
            worksheet_write_string(worksheet, currentRow, 3, words[i].isFound() ? "TRUE" : "FALSE", nullptr);

            // Direção
            if (words[i].isFound()) {
                worksheet_write_string(worksheet, currentRow, 4, directionToString(words[i].getDirection()).c_str(), nullptr);
            } else {
                worksheet_write_string(worksheet, currentRow, 4, "N/A", nullptr);
            }
        }

        // Auto-ajusta colunas
        worksheet_set_column(worksheet, 0, 0, 15, nullptr); // Coluna da palavra
        worksheet_set_column(worksheet, 1, 2, 8, nullptr);  // Colunas linha/coluna
        worksheet_set_column(worksheet, 3, 3, 8, nullptr);  // Coluna encontrada
        worksheet_set_column(worksheet, 4, 4, 15, nullptr); // Coluna direção

        // Define colunas da matriz como estreitas para caracteres únicos
        for (size_t j = 0; j < matrix[0].size(); j++) {
            worksheet_set_column(worksheet, j, j, 3, nullptr);
        }

        // Fecha pasta de trabalho
        lxw_error error = workbook_close(workbook);
        if (error != LXW_NO_ERROR) {
            throw std::runtime_error("Erro ao salvar arquivo XLSX");
        }
    }

    // Gera arquivo de saída (chama geração XLSX)
    void generateOutput() {
        generateXLSXOutput(); // Gera XLSX ao invés de TXT
    }

    // Processa matriz usando programação paralela com fork e memória compartilhada
    void processMatrix() {
        if (matrix.empty() || words.empty()) {
            return;
        }

        int rows = matrix.size();
        int cols = matrix[0].size();
        int wordCount = words.size();

        // Calcula tamanhos necessários para memória compartilhada
        size_t matrix_size = rows * cols * sizeof(char);
        size_t words_size = wordCount * sizeof(Word);
        size_t total_size = matrix_size + words_size + 3 * sizeof(int);

        // Cria segmento de memória compartilhada
        int shm_fd = shm_open("/word_search_data", O_CREAT | O_RDWR, 0666);
        if (shm_fd == -1) {
            perror("shm_open failed");
            return;
        }

        if (ftruncate(shm_fd, total_size) == -1) {
            perror("ftruncate failed");
            close(shm_fd);
            return;
        }

        // Mapeia memória compartilhada
        void* shared_mem = mmap(0, total_size, PROT_READ | PROT_WRITE, MAP_SHARED, shm_fd, 0);
        if (shared_mem == MAP_FAILED) {
            perror("mmap failed");
            close(shm_fd);
            return;
        }

        // Organiza dados na memória compartilhada
        int* shared_dimensions = (int*)shared_mem;
        shared_dimensions[0] = rows;
        shared_dimensions[1] = cols;
        shared_dimensions[2] = wordCount;

        char* shared_matrix = (char*)((int*)shared_mem + 3);
        Word* shared_words = (Word*)(shared_matrix + matrix_size);

        // Copia matriz para memória compartilhada
        for (int i = 0; i < rows; i++) {
            for (int j = 0; j < cols; j++) {
                shared_matrix[i * cols + j] = matrix[i][j];
            }
        }

        // Copia objetos Word para memória compartilhada
        for (int i = 0; i < wordCount; i++) {
            shared_words[i] = words[i];
        }

        // Cria semáforo para sincronização entre processos
        sem_t* sem = sem_open("/word_search_sem", O_CREAT, 0666, 1);
        if (sem == SEM_FAILED) {
            perror("sem_open failed");
            munmap(shared_mem, total_size);
            close(shm_fd);
            return;
        }

        // Define todas as 8 direções de busca
        std::vector<direction> directions = {
            under, above, right, left,
            right_above, right_under, left_above, left_under
        };

        std::vector<pid_t> child_pids;

        // Cria um processo filho para cada direção
        for (direction dir : directions) {
            pid_t pid = fork();

            if (pid == 0) {
                // Processo filho: busca palavras na direção designada
                searchInDirectionShared(dir, shared_matrix, shared_words, rows, cols, wordCount, sem);
                exit(0);
            } else if (pid > 0) {
                child_pids.push_back(
pid);
            } else {
                perror("fork failed");
            }
        }

        // Aguarda todos os processos filhos terminarem
        for (pid_t pid : child_pids) {
            int status;
            waitpid(pid, &status, 0);
        }

        // Copia objetos Word atualizados de volta da memória compartilhada
        for (int i = 0; i < wordCount; i++) {
            words[i] = shared_words[i];
        }

        // Limpa recursos de memória compartilhada
        munmap(shared_mem, total_size);
        close(shm_fd);
        shm_unlink("/word_search_data");
        sem_close(sem);
        sem_unlink("/word_search_sem");
    }
};

#endif //UNTITLED_TEXTFILE_H
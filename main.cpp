#include <FL/Fl.H>
#include <FL/Fl_Window.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_File_Chooser.H>
#include <FL/fl_ask.H>
#include <FL/Fl_Progress.H>
#include <FL/Fl_Scroll.H>
#include <FL/Fl_Group.H>
#include <FL/fl_draw.H>
#include <iostream>
#include <string>
#include "TextFile.h"

// Classe que cria botões modernos com estilo personalizado
class ModernButton : public Fl_Button {
public:
    // Construtor: define aparência inicial do botão
    ModernButton(int x, int y, int w, int h, const char* label = 0) : Fl_Button(x, y, w, h, label) {
        box(FL_FLAT_BOX);
        color(fl_rgb_color(70, 130, 180));
        selection_color(fl_rgb_color(100, 149, 237));
        labelcolor(FL_WHITE);
        labelfont(FL_HELVETICA_BOLD);
        labelsize(14);
    }

    // Desenha o botão com cores que mudam conforme interação do usuário
    void draw() override {
        if (value()) {
            color(fl_rgb_color(100, 149, 237));
        } else if (Fl::belowmouse() == this) {
            color(fl_rgb_color(135, 206, 250));
        } else {
            color(fl_rgb_color(70, 130, 180));
        }
        Fl_Button::draw();
    }
};

// Classe para caixas de status que mostram informações ao usuário
class StatusBox : public Fl_Box {
public:
    // Construtor: configura aparência da caixa de status
    StatusBox(int x, int y, int w, int h, const char* label = 0) : Fl_Box(x, y, w, h, label) {
        box(FL_FLAT_BOX);
        color(fl_rgb_color(248, 248, 255));
        labelcolor(fl_rgb_color(70, 70, 70));
        align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE | FL_ALIGN_WRAP);
        labelfont(FL_HELVETICA);
        labelsize(12);
    }

    // Atualiza o texto e cor da caixa de status
    void setStatus(const std::string& text, Fl_Color textColor = fl_rgb_color(70, 70, 70)) {
        copy_label(text.c_str());
        labelcolor(textColor);
        redraw();
    }
};

// Forward declaration
class WordSearchGUI;

// Janela principal personalizada que gerencia redimensionamento
class MainWindow : public Fl_Window {
private:
    WordSearchGUI* gui;

public:
    // Construtor da janela principal
    MainWindow(int w, int h, const char* title, WordSearchGUI* g)
        : Fl_Window(w, h, title), gui(g) {}

    // Redimensiona a janela e reorganiza elementos
    void resize(int x, int y, int w, int h) override;
};

// Classe principal da interface gráfica do caça-palavras
class WordSearchGUI {
private:
    MainWindow* window;
    ModernButton* selectFileBtn;
    ModernButton* processBtn;
    StatusBox* statusBox;
    StatusBox* filePathBox;
    Fl_Progress* progressBar;
    Fl_Group* mainGroup;
    Fl_Box* header;
    Fl_Box* subtitle;
    Fl_Group* contentArea;
    Fl_Box* step1;
    Fl_Box* step2;
    Fl_Box* statusLabel;
    Fl_Box* footer;
    std::string inputFilePath;

    static const int MIN_WIDTH = 600;
    static const int MIN_HEIGHT = 400;
    static const int MARGIN = 20;
    static const int HEADER_HEIGHT = 80;
    static const int FOOTER_HEIGHT = 30;
    static const int STEP_SIZE = 20;
    static const int BUTTON_HEIGHT = 35;

public:
    // Construtor: inicializa toda a interface gráfica
    WordSearchGUI() {
        // Cria janela principal redimensionável
        window = new MainWindow(MIN_WIDTH, MIN_HEIGHT, "Pesca palavras", this);
        window->color(fl_rgb_color(245, 245, 245));
        window->size_range(MIN_WIDTH, MIN_HEIGHT);
        window->callback(window_close_cb, this);

        createInterface();
        layoutInterface();

        window->end();
        window->resizable(window);
    }

    ~WordSearchGUI() {
        delete window;
    }

    // Cria todos os elementos da interface (botões, caixas, etc.)
    void createInterface() {
        // Seção do cabeçalho
        header = new Fl_Box(0, 0, 0, 0);
        header->box(FL_FLAT_BOX);
        header->color(fl_rgb_color(25, 25, 112));
        header->label("Caça Palavras");
        header->labelcolor(FL_WHITE);
        header->labelfont(FL_HELVETICA_BOLD);
        header->labelsize(20);
        header->align(FL_ALIGN_CENTER);

        // Subtítulo
        subtitle = new Fl_Box(0, 0, 0, 0);
        subtitle->box(FL_NO_BOX);
        subtitle->label("Busca pararela usando fork e memória compartilhada");
        subtitle->labelcolor(fl_rgb_color(200, 200, 200));
        subtitle->labelfont(FL_HELVETICA);
        subtitle->labelsize(12);
        subtitle->align(FL_ALIGN_CENTER);

        // Área principal do conteúdo
        contentArea = new Fl_Group(0, 0, 0, 0);
        contentArea->box(FL_FLAT_BOX);
        contentArea->color(FL_WHITE);

        // Indicadores de etapa
        step1 = new Fl_Box(0, 0, STEP_SIZE, STEP_SIZE, "1");
        step1->box(FL_ROUND_UP_BOX);
        step1->color(fl_rgb_color(70, 130, 180));
        step1->labelcolor(FL_WHITE);
        step1->labelfont(FL_HELVETICA_BOLD);

        // Seção de seleção de arquivo
        selectFileBtn = new ModernButton(0, 0, 0, BUTTON_HEIGHT, "Escolha o arquivo");
        selectFileBtn->callback(selectFile_cb, this);

        filePathBox = new StatusBox(0, 0, 0, BUTTON_HEIGHT, "Sem arquivo(s) selecionado(s)");
        filePathBox->box(FL_DOWN_BOX);
        filePathBox->color(fl_rgb_color(250, 250, 250));

        // Etapa 2
        step2 = new Fl_Box(0, 0, STEP_SIZE, STEP_SIZE, "2");
        step2->box(FL_ROUND_UP_BOX);
        step2->color(fl_rgb_color(169, 169, 169));
        step2->labelcolor(FL_WHITE);
        step2->labelfont(FL_HELVETICA_BOLD);

        // Seção de processamento
        processBtn = new ModernButton(0, 0, 0, BUTTON_HEIGHT, "Buscar Palavras");
        processBtn->callback(processFile_cb, this);
        processBtn->deactivate();
        processBtn->color(fl_rgb_color(169, 169, 169));

        // Barra de progresso
        progressBar = new Fl_Progress(0, 0, 0, BUTTON_HEIGHT);
        progressBar->minimum(0);
        progressBar->maximum(100);
        progressBar->value(0);
        progressBar->color(fl_rgb_color(240, 240, 240));
        progressBar->selection_color(fl_rgb_color(70, 130, 180));
        progressBar->hide();

        // Seção de status
        statusLabel = new Fl_Box(0, 0, 0, 0, "Status:");
        statusLabel->labelfont(FL_HELVETICA_BOLD);
        statusLabel->labelcolor(fl_rgb_color(70, 70, 70));
        statusLabel->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);

        statusBox = new StatusBox(0, 0, 0, 0, "Pronto para começar procurar palavras :D\n\n");
        statusBox->box(FL_DOWN_BOX);

        contentArea->end();

        // Rodapé
        footer = new Fl_Box(0, 0, 0, FOOTER_HEIGHT);
        footer->box(FL_FLAT_BOX);
        footer->color(fl_rgb_color(230, 230, 230));
        footer->label("© 2025 - Erick e Melissa - Sistemas Operacionais");
        footer->labelcolor(fl_rgb_color(100, 100, 100));
        footer->labelfont(FL_HELVETICA);
        footer->labelsize(10);
        footer->align(FL_ALIGN_CENTER);
    }

    // Organiza o layout dos elementos na janela
    void layoutInterface() {
        int w = window->w();
        int h = window->h();

        // Layout do cabeçalho
        header->resize(0, 0, w, HEADER_HEIGHT);
        subtitle->resize(MARGIN, HEADER_HEIGHT - 25, w - 2*MARGIN, 20);

        // Layout da área de conteúdo
        int contentY = HEADER_HEIGHT + MARGIN;
        int contentH = h - HEADER_HEIGHT - FOOTER_HEIGHT - 2*MARGIN;
        contentArea->resize(MARGIN, contentY, w - 2*MARGIN, contentH);

        // Calcular larguras dinâmicas dos botões e elementos
        int availableWidth = w - 4*MARGIN;
        int buttonWidth = availableWidth / 3;
        int pathBoxWidth = availableWidth - buttonWidth - MARGIN;

        // Layout da Etapa 1
        int currentY = contentY + MARGIN;
        step1->resize(2*MARGIN, currentY, STEP_SIZE, STEP_SIZE);

        selectFileBtn->resize(2*MARGIN + STEP_SIZE + MARGIN, currentY - 5, buttonWidth, BUTTON_HEIGHT);
        filePathBox->resize(2*MARGIN + STEP_SIZE + buttonWidth + 2*MARGIN, currentY - 5, pathBoxWidth, BUTTON_HEIGHT);

        // Layout da Etapa 2
        currentY += BUTTON_HEIGHT + MARGIN + 5;
        step2->resize(2*MARGIN, currentY, STEP_SIZE, STEP_SIZE);

        processBtn->resize(2*MARGIN + STEP_SIZE + MARGIN, currentY - 5, buttonWidth, BUTTON_HEIGHT);
        progressBar->resize(2*MARGIN + STEP_SIZE + buttonWidth + 2*MARGIN, currentY - 5, pathBoxWidth, BUTTON_HEIGHT);

        // Layout da seção de status
        currentY += BUTTON_HEIGHT + MARGIN + 10;
        statusLabel->resize(2*MARGIN, currentY, availableWidth/3, 20);

        currentY += 25;
        int statusBoxHeight = contentH - (currentY - contentY) - MARGIN;
        statusBox->resize(2*MARGIN, currentY, availableWidth, statusBoxHeight);

        // Layout do rodapé
        footer->resize(0, h - FOOTER_HEIGHT, w, FOOTER_HEIGHT);

        window->redraw();
    }

    // Mostra a janela na tela
    void show() {
        window->show();
    }

    // Reorganiza elementos quando janela é redimensionada
    void handleResize() {
        layoutInterface();
    }

    // Callback: executa quando usuário fecha a janela
    static void window_close_cb(Fl_Widget* w, void* data) {
        exit(0);
    }

    // Callback: executa quando usuário clica em "Escolher arquivo"
    static void selectFile_cb(Fl_Widget*, void* data) {
        WordSearchGUI* gui = (WordSearchGUI*)data;
        gui->selectFile();
    }

    // Callback: executa quando usuário clica em "Buscar Palavras"
    static void processFile_cb(Fl_Widget*, void* data) {
        WordSearchGUI* gui = (WordSearchGUI*)data;
        gui->processFile();
    }

    // Abre diálogo para usuário selecionar arquivo de texto
    void selectFile() {
        Fl_File_Chooser chooser(".", "Text Files (*.txt)", Fl_File_Chooser::SINGLE, "Selecione o arquivo de busca");
        chooser.show();

        while(chooser.shown()) {
            Fl::wait();
        }

        if (chooser.value() != nullptr) {
            inputFilePath = std::string(chooser.value());

            // Remove qualquer esquema file:// se presente
            if (inputFilePath.length() >= 7 && inputFilePath.substr(0, 7) == "file://") {
                inputFilePath = inputFilePath.substr(7);
            }

            // Extrai nome do arquivo para exibição
            std::string filename = inputFilePath;
            size_t lastSlash = filename.find_last_of("/\\");
            if (lastSlash != std::string::npos) {
                filename = filename.substr(lastSlash + 1);
            }

            // Trunca nome do arquivo se muito longo
            if (filename.length() > 25) {
                filename = filename.substr(0, 22) + "...";
            }

            filePathBox->setStatus("✓ " + filename, fl_rgb_color(0, 128, 0));

            // Atualiza indicador da etapa 2
            processBtn->activate();
            processBtn->color(fl_rgb_color(70, 130, 180));
            step2->color(fl_rgb_color(70, 130, 180));

            statusBox->setStatus("Arquivo carregado!\nClique em buscar palavras",
                               fl_rgb_color(0, 128, 0));

            window->redraw();
        }
    }

    // Processa arquivo selecionado e executa busca de palavras
    void processFile() {
        if (inputFilePath.empty()) {
            fl_alert("Selecione um arquivo antes de procurar as palavras.");
            return;
        }

        try {
            // Mostra barra de progresso e esconde botão de processar temporariamente
            progressBar->show();
            processBtn->hide();
            progressBar->value(10);
            statusBox->setStatus("Carregando arquivo inicial...", fl_rgb_color(70, 130, 180));
            layoutInterface(); // Reorganiza layout para mostrar barra de progresso
            Fl::flush();

            TextFile textFile;
            textFile.setOriginalFile(inputFilePath);

            progressBar->value(30);
            statusBox->setStatus("Arquivo carregado iniciando busca...", fl_rgb_color(70, 130, 180));
            window->redraw();
            Fl::flush();

            // Pergunta localização do arquivo de saída
            Fl_File_Chooser saveChooser(".", "Excel Files (*.xlsx)", Fl_File_Chooser::CREATE, "Save Search Results");
            saveChooser.show();

            while(saveChooser.shown()) {
                Fl::wait();
            }

            if (saveChooser.value() != nullptr) {
                std::string outputPath = std::string(saveChooser.value());

                // Remove qualquer esquema file:// se presente
                if (outputPath.length() >= 7 && outputPath.substr(0, 7) == "file://") {
                    outputPath = outputPath.substr(7);
                }

                progressBar->value(50);
                statusBox->setStatus("Começando busca paralela com 8 processos...", fl_rgb_color(70, 130, 180));
                window->redraw();
                Fl::flush();

                textFile.processMatrix();

                progressBar->value(80);
                statusBox->setStatus("Busca finalizada...", fl_rgb_color(70, 130, 180));
                window->redraw();
                Fl::flush();

                textFile.setOutputFile(outputPath);
                textFile.generateOutput();

                progressBar->value(100);
                statusBox->setStatus("Arquivo processado completamente!\nResultados salvos no arquivo de saída.",
                                   fl_rgb_color(0, 128, 0));
                window->redraw();

                // Extrai nome do arquivo de saída para exibição
                std::string outputFilename = outputPath;
                size_t lastSlash = outputFilename.find_last_of("/\\");
                if (lastSlash != std::string::npos) {
                    outputFilename = outputFilename.substr(lastSlash + 1);
                }

                std::string successMsg = "Busca finalizada com sucesso!\n\n";
                successMsg += "Busca com processamento paralelo completa\n";
                successMsg += "Resultados salvo em: " + outputFilename + "\n\n";
                successMsg += "Foram usados 8 processos\npara cada direção paralelamente.\n\n";
                successMsg += "Arquivo Excel gerado com matriz destacada e tabela de resultados.";

                fl_message_title("Search Complete");
                fl_message("%s", successMsg.c_str());

                // Reseta para próximo arquivo
                resetInterface();

            } else {
                // Usuário cancelou - restaura botão de processar
                progressBar->hide();
                processBtn->show();
                layoutInterface();
                statusBox->setStatus("Ação cancelada pelo usuário.", fl_rgb_color(255, 140, 0));
                window->redraw();
            }

        } catch (const std::exception& e) {
            // Erro ocorreu - restaura botão de processar
            progressBar->hide();
            processBtn->show();
            layoutInterface();

            std::string errorMsg = "Erro:\n" + std::string(e.what());
            fl_alert("%s", errorMsg.c_str());

            statusBox->setStatus("❌ Erro ocorrido, cheque o formato do arquivo.",
                               fl_rgb_color(220, 20, 60));
            window->redraw();
        }
    }

    // Reseta interface para próxima busca
    void resetInterface() {
        inputFilePath.clear();
        filePathBox->setStatus("Nenhum arquivo selecionado");
        processBtn->activate();
        processBtn->color(fl_rgb_color(169, 169, 169));
        processBtn->show();
        progressBar->hide();
        progressBar->value(0);

        // Reseta indicadores de etapa
        step2->color(fl_rgb_color(169, 169, 169));

        statusBox->setStatus("Pronto para próxima busca.\nSelecione outro arquivo.");
        layoutInterface();
        window->redraw();
    }
};

// Implementa redimensionamento da janela principal
void MainWindow::resize(int x, int y, int w, int h) {
    Fl_Window::resize(x, y, w, h);
    if (gui) {
        gui->handleResize();
    }
}

// Função principal: inicia aplicação
int main() {
    Fl::scheme("gtk+");
    WordSearchGUI gui;
    gui.show();
    return Fl::run();
}

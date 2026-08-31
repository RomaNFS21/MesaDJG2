#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"

#include <iostream>
#include <vector>
#include <string>
#include <mutex>
#include <memory>
#include <algorithm>
#include <cctype>
#include <filesystem>

namespace fs = std::filesystem;

std::string paraMinusculas(std::string texto) {
    std::transform(texto.begin(), texto.end(), texto.begin(),
                   [](unsigned char c){ return std::tolower(c); });
    return texto;
}

class FaixaAudio {
private:
    std::string nome;
    std::string caminhoArquivo;
    
    ma_sound som;
    bool somCarregado = false;
    bool emMute = false;
    float pitch = 1.0f;

public:
    FaixaAudio(ma_engine* engineShared, std::string n, std::string arquivo) 
        : nome(paraMinusculas(n)), caminhoArquivo(arquivo) {
        
        if (!fs::exists(caminhoArquivo)) {
            std::cout << "[ERRO DE ARQUIVO] Nao encontrado: " << caminhoArquivo << "\n";
            return;
        }

        ma_result result = ma_sound_init_from_file(engineShared, caminhoArquivo.c_str(), MA_SOUND_FLAG_DECODE, NULL, NULL, &som);
        
        if (result == MA_SUCCESS) {
            somCarregado = true;
            ma_sound_set_looping(&som, MA_TRUE);
            emMute = false;
        } else {
            std::cout << "[ERRO MINIAUDIO " << result << "] Falha ao carregar MP3: " << caminhoArquivo << "\n";
        }
    }

    void pausar() { 
        if (somCarregado && !emMute) {
            ma_sound_set_volume(&som, 0.0f); 
            emMute = true; 
        }
    }

    void retomar() { 
        if (somCarregado && emMute) {
            ma_sound_set_volume(&som, 1.0f); 
            emMute = false; 
        }
    }

    void setPitch(float novoPitch) { 
        pitch = novoPitch;
        if (somCarregado) {
            ma_sound_set_pitch(&som, pitch);
        }
    }

    ma_uint64 getCursorFrames() const {
        if (!somCarregado) return 0;
        ma_uint64 cursor = 0;
        ma_sound_get_cursor_in_pcm_frames(const_cast<ma_sound*>(&som), &cursor);
        return cursor;
    }

    void sincronizarCursor(ma_uint64 frameAlvo) {
        if (somCarregado) {
            ma_sound_seek_to_pcm_frame(&som, frameAlvo);
        }
    }

    void iniciarSincronizado(ma_uint64 tempoGlobal) {
        if (somCarregado) {
            ma_sound_set_start_time_in_pcm_frames(&som, tempoGlobal);
            ma_sound_set_volume(&som, 1.0f);
            ma_sound_start(&som);
            emMute = false;
        }
    }

    float getPitch() const { return pitch; }
    bool isTocando() const { return !emMute; }
    bool isCarregado() const { return somCarregado; }
    std::string getNome() const { return nome; }

    void parar() {
        if (somCarregado) {
            somCarregado = false;
            ma_sound_stop(&som);
            ma_sound_uninit(&som);
        }
    }

    ~FaixaAudio() {
        parar();
    }
};

class MesaDJ {
private:
    ma_engine mainEngine;
    bool engineOk = false;

    std::vector<std::unique_ptr<FaixaAudio>> faixas;
    std::mutex mesaMtx;
    std::string musicaAtual = "";

    void darPlayGeralInterno() {
        ma_uint64 tempoAtual = ma_engine_get_time_in_pcm_frames(&mainEngine);
        ma_uint32 sampleRate = ma_engine_get_sample_rate(&mainEngine);
        ma_uint64 tempoLargada = tempoAtual + (sampleRate * 0.1);

        for (auto& f : faixas) {
            f->iniciarSincronizado(tempoLargada);
        }
    }

public:
    MesaDJ() {
        if (ma_engine_init(NULL, &mainEngine) == MA_SUCCESS) {
            engineOk = true;
        } else {
            std::cout << "[ERRO CRITICO] Falha ao inicializar o motor de audio!\n";
        }
    }

    void listarMusicasDisponiveis() {
        std::string pastaBase = "./musicas/";
        if (!fs::exists(pastaBase)) {
            fs::create_directories(pastaBase);
            std::cout << "[AVISO] Pasta './musicas/' criada. Coloque as subpastas de musicas nela.\n";
            return;
        }

        std::cout << "\n--- [MUSICAS DISPONIVEIS] ---\n";
        bool achou = false;
        for (const auto& entry : fs::directory_iterator(pastaBase)) {
            if (entry.is_directory()) {
                std::cout << " - " << entry.path().filename().string() << "\n";
                achou = true;
            }
        }
        if (!achou) std::cout << "Nenhuma subpasta encontrada em ./musicas/\n";
        std::cout << "-----------------------------\n> " << std::flush;
    }

    bool carregarMusica(std::string nomePasta) {
        if (!engineOk) return false;

        std::lock_guard<std::mutex> lock(mesaMtx);
        std::string caminho = "./musicas/" + nomePasta;

        if (!fs::exists(caminho) || !fs::is_directory(caminho)) {
            std::cout << "[ERRO] Pasta nao encontrada: " << caminho << "\n> " << std::flush;
            return false;
        }

        faixas.clear();

        for (const auto& entry : fs::directory_iterator(caminho)) {
            if (entry.is_regular_file() && entry.path().extension() == ".mp3") {
                std::string nomeStem = entry.path().stem().string();
                auto f = std::make_unique<FaixaAudio>(&mainEngine, nomeStem, entry.path().string());
                faixas.push_back(std::move(f));
            }
        }

        if (faixas.empty()) {
            std::cout << "[ERRO] Nenhum arquivo .mp3 encontrado em: " << caminho << "\n> " << std::flush;
            return false;
        }

        musicaAtual = nomePasta;
        darPlayGeralInterno();
        std::cout << "\n[SUCESSO] Musica '" << musicaAtual << "' carregada com " << faixas.size() << " faixas!\n";
        return true;
    }

    void exibirAjuda() {
        std::cout << "\n=============================================\n";
        std::cout << "         MANUAL DE COMANDOS MESA DJ          \n";
        std::cout << "=============================================\n";
        std::cout << "  musicas              : Lista todas as musicas disponiveis\n";
        std::cout << "  carregar <nome>      : Carrega uma nova musica da pasta\n";
        std::cout << "  pause <nome>         : Silencia uma faixa especifica\n";
        std::cout << "  play <nome>          : Retoma o som de uma faixa\n";
        std::cout << "  bpm <nome> <float>   : Altera velocidade de uma faixa\n";
        std::cout << "  bpm todos <float>    : Altera velocidade de todas as faixas\n";
        std::cout << "  status               : Exibe o estado da musica atual\n";
        std::cout << "  ajuda / help         : Mostra esta lista de comandos\n";
        std::cout << "  sair                 : Encerra o programa\n";
        std::cout << "=============================================\n> " << std::flush;
    }

    void exibirStatus() {
        std::cout << "\n--- [STATUS: " << (musicaAtual.empty() ? "NENHUMA" : musicaAtual) << "] ---\n";
        for (const auto& f : faixas) {
            std::string status = f->isCarregado() ? (f->isTocando() ? "TOCANDO" : "PAUSADO ") : "ERRO ARQ";
            std::cout << "[" << status << "] "
                      << f->getNome() << " | Pitch: " << f->getPitch() << "x\n";
        }
        std::cout << "---------------------------------\n> " << std::flush;
    }

    void pausar(std::string nome) {
        nome = paraMinusculas(nome);
        std::lock_guard<std::mutex> lock(mesaMtx);
        bool alterou = false;
        for (auto& f : faixas) {
            if (f->getNome() == nome && f->isTocando()) {
                f->pausar();
                alterou = true;
            }
        }
        if (alterou) exibirStatus();
    }

    void retomar(std::string nome) {
        nome = paraMinusculas(nome);
        std::lock_guard<std::mutex> lock(mesaMtx);
        bool alterou = false;
        for (auto& f : faixas) {
            if (f->getNome() == nome && !f->isTocando()) {
                f->retomar();
                alterou = true;
            }
        }
        if (alterou) exibirStatus();
    }

    void alterarVelocidade(std::string nome, float pitch) {
        nome = paraMinusculas(nome);
        std::lock_guard<std::mutex> lock(mesaMtx);
        
        ma_uint64 cursorRef = 0;
        bool achouRef = false;

        if (nome == "todos") {
            if (!faixas.empty() && faixas[0]->isCarregado()) {
                cursorRef = faixas[0]->getCursorFrames();
                achouRef = true;
            }
        } else {
            // 1ª Prioridade: Buscar outra faixa que esteja rodando na velocidade normal (1.0x)
            for (const auto& f : faixas) {
                if (f->isCarregado() && f->getNome() != nome && f->getPitch() == 1.0f) {
                    cursorRef = f->getCursorFrames();
                    achouRef = true;
                    break;
                }
            }
            // 2ª Prioridade: Se nenhuma estiver em 1.0x, usa qualquer outra faixa diferente da atual
            if (!achouRef) {
                for (const auto& f : faixas) {
                    if (f->isCarregado() && f->getNome() != nome) {
                        cursorRef = f->getCursorFrames();
                        achouRef = true;
                        break;
                    }
                }
            }
        }

        bool alterou = false;
        for (auto& f : faixas) {
            if (nome == "todos" || f->getNome() == nome) {
                f->setPitch(pitch);
                if (achouRef) {
                    f->sincronizarCursor(cursorRef);
                }
                alterou = true;
            }
        }
        if (alterou) exibirStatus();
    }

    void encerrar() {
        std::lock_guard<std::mutex> lock(mesaMtx);
        faixas.clear();
        if (engineOk) {
            ma_engine_uninit(&mainEngine);
            engineOk = false;
        }
    }

    ~MesaDJ() {
        encerrar();
    }
};

int main() {
    MesaDJ mesa;

    mesa.exibirAjuda();
    mesa.listarMusicasDisponiveis();

    std::string comando;
    while (true) {
        if (!(std::cin >> comando)) break;

        comando = paraMinusculas(comando);

        if (comando == "sair") {
            break;
        } else if (comando == "musicas") {
            mesa.listarMusicasDisponiveis();
        } else if (comando == "carregar") {
            std::string nomePasta;
            std::cin >> nomePasta;
            if (mesa.carregarMusica(nomePasta)) {
                mesa.exibirStatus();
            }
        } else if (comando == "pause") {
            std::string nome;
            std::cin >> nome;
            mesa.pausar(nome);
        } else if (comando == "play") {
            std::string nome;
            std::cin >> nome;
            mesa.retomar(nome);
        } else if (comando == "bpm") {
            std::string nome;
            float valor;
            std::cin >> nome >> valor;
            mesa.alterarVelocidade(nome, valor);
        } else if (comando == "status") {
            mesa.exibirStatus();
        } else if (comando == "ajuda" || comando == "help") {
            mesa.exibirAjuda();
        } else {
            std::cout << "[COMANDO INVALIDO] Digite 'ajuda' para ver os comandos disponiveis.\n> " << std::flush;
        }
    }

    mesa.encerrar();
    return 0;
}
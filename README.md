🎧 Aplicação em C++ baseada na biblioteca miniaudio para execução, controle de faixas (stems) e alteração de velocidade (BPM/pitch) em tempo real via linha de comando. 🎧

O projeto permite carregar músicas separadas em diferentes canais (como vocal, bateria, baixo, instrumentais) e controlá-las de forma sincronizada.

🚀 Funcionalidades
Sincronização em tempo real: Reprodução sincronizada em nível de quadros (pcm frames) para manter todas as faixas alinhadas.

Controle por faixa: Mutar, retomar e ajustar a velocidade (pitch/BPM) individualmente ou de todas as faixas ao mesmo tempo.

Busca automática: Detecção dinâmica de subpastas e arquivos .mp3 no diretório de músicas.

Gerenciamento seguro de memória: Estrutura desenvolvida sem risco de double free ou vazamentos ao trocar de faixa/música.

🎵 Preparando as Músicas (Stems)
Para aproveitar ao máximo a mesa DJ, você deve separar os instrumentos das suas músicas favoritas em faixas individuais (stems).

Recomendamos utilizar o Ultimate Vocal Remover (UVR), uma ferramenta gratuita e de código aberto baseada em IA para isolar vocais e instrumentos de qualquer música.

Estrutura de Pastas
Após exportar as faixas em .mp3 usando o Ultimate Vocal Remover, organize os arquivos dentro do diretório ./musicas/ seguindo o formato abaixo:

<pre>
meu_projeto/
├── musicas/
│   ├── musica_exemplo_1/
│   │   ├── vocal.mp3
│   │   ├── drums.mp3
│   │   ├── bass.mp3
│   │   └── other.mp3
│   └── musica_exemplo_2/
│       ├── vocal.mp3
│       └── instrumental.mp3
└── main.cpp
</pre>

🛠️ Como Compilar
Pré-requisitos

Compilador C++ com suporte ao C++17 (GCC, Clang ou MSVC).

O arquivo de cabeçalho único miniaudio.h no mesmo diretório do projeto (ou no include path).

Comando de Compilação

No Linux / macOS:
<pre> g++ -std=c++17 main.cpp -lpthread -ldl -lm -o mesa_dj </pre>

No Windows (MinGW):
<pre>g++ -std=c++17 main.cpp -o mesa_dj.exe </pre>

💻 Como Usar
Execute o binário gerado para iniciar o terminal interativo:
<pre> ./mesa_dj </pre>


🕹️Comandos Disponíveis

| Comando | Descrição | Exemplo |
| :--- | :--- | :--- |
| `musicas` | Lista todas as pastas de músicas disponíveis em `./musicas/` | `musicas` |
| `carregar <nome_da_pasta>` | Carrega e inicia todas as faixas da pasta | `carregar musica_exemplo_1` |
| `pause <nome_da_faixa>` | Silencia uma faixa específica | `pause vocal` |
| `play <nome_da_faixa>` | Retoma o som de uma faixa pausada | `play vocal` |
| `bpm <nome_da_faixa> <float>` | Altera a velocidade de uma faixa específica | `bpm drums 1.2` |
| `bpm todos <float>` | Altera a velocidade de todas as faixas sincronizadamente | `bpm todos 1.0` |
| `status` | Exibe o estado e velocidade de cada faixa | `status` |
| `ajuda` ou `help` | Exibe o menu de comandos no terminal | `ajuda` |
| `sair` | Encerra o aplicativo liberando o motor de áudio | `sair` |

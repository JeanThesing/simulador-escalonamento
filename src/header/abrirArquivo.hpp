#pragma once
#include <filesystem>
#include <string>

// Abertura de arquivos/pastas com o programa padrao do sistema operacional.
//
// Por que existe: depois de exportar o Gantt (SVG), a interface oferece botoes para ABRIR a
// imagem direto (no navegador/visualizador padrao) e para abrir a pasta onde ela foi salva,
// sem o usuario precisar procurar o arquivo na pasta do projeto.
//
// Fica em um arquivo proprio porque a implementacao no Windows precisa de <windows.h>, que
// define nomes que colidem com a Raylib (CloseWindow, Rectangle, DrawText...). Assim nenhum
// arquivo que usa a Raylib precisa incluir <windows.h>.
//
// Recebem std::filesystem::path (e nao string) para funcionar com caminhos com acentos no Windows
// (ex.: C:\Users\Joao\Desktop\gantt.svg), onde a conversao para string de 8 bits perderia caracteres.

// Abre o arquivo com o programa padrao (para .svg normalmente o navegador).
// Retorna false e preenche 'erro' (mensagem para o usuario) se nao conseguir.
bool abrirComProgramaPadrao(const std::filesystem::path &arquivo, std::string &erro);

// Abre o gerenciador de arquivos na pasta que contem o arquivo (no Windows, ja seleciona o arquivo).
bool abrirPastaDoArquivo(const std::filesystem::path &arquivo, std::string &erro);

#include "header/abrirArquivo.hpp"

#include <cstdlib>
#include <system_error>

#if defined(_WIN32)
// WIN32_LEAN_AND_MEAN e NOMINMAX reduzem o que o windows.h traz e evitam as macros min/max.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <shellapi.h>
#endif

namespace
{
    // Valida que o arquivo existe antes de tentar abrir, para dar uma mensagem clara
    // (ex.: o usuario apagou o gantt.svg depois de exporta-lo).
    bool arquivoExiste(const std::filesystem::path &arquivo, std::string &erro)
    {
        std::error_code ec; // versao sem excecao
        if (arquivo.empty() || !std::filesystem::exists(arquivo, ec))
        {
            erro = "o arquivo nao existe mais (foi movido ou apagado?). Exporte o Gantt novamente.";
            return false;
        }
        return true;
    }

#if !defined(_WIN32)
    // Coloca o texto entre aspas simples para o shell, tratando aspas simples dentro dele
    // (' vira '\''). Evita que um nome de pasta com espaco ou caractere especial quebre o comando.
    std::string entreAspas(const std::string &texto)
    {
        std::string r = "'";
        for (char c : texto)
        {
            if (c == '\'')
                r += "'\\''";
            else
                r += c;
        }
        return r + "'";
    }

    // Executa "<abridor> '<alvo>'" sem bloquear a interface (o '&' manda para segundo plano)
    // e sem poluir o terminal (saidas descartadas).
    bool executarAbridor(const std::string &alvo, std::string &erro)
    {
#if defined(__APPLE__)
        const char *abridor = "open";
#else
        const char *abridor = "xdg-open"; // Linux/BSD com ambiente grafico
#endif
        // Primeiro confirma que o comando existe: o shell devolve 0 para um comando que roda em
        // segundo plano ('&') mesmo quando ele nao existe, entao sem esta checagem a falha passaria
        // despercebida e o usuario clicaria no botao sem nada acontecer e sem nenhuma explicacao.
        const std::string verifica = std::string("command -v ") + abridor + " >/dev/null 2>&1";
        if (std::system(verifica.c_str()) != 0)
        {
            erro = std::string("o comando \"") + abridor + "\" nao esta instalado neste sistema. Abra manualmente: " + alvo;
            return false;
        }

        const std::string comando = std::string(abridor) + " " + entreAspas(alvo) + " >/dev/null 2>&1 &";
        if (std::system(comando.c_str()) != 0)
        {
            erro = std::string("nao foi possivel executar \"") + abridor + "\". Abra manualmente: " + alvo;
            return false;
        }
        return true;
    }
#endif
}

bool abrirComProgramaPadrao(const std::filesystem::path &arquivo, std::string &erro)
{
    erro.clear();
    if (!arquivoExiste(arquivo, erro))
        return false;

#if defined(_WIN32)
    // ShellExecuteW (versao Unicode): abre com o programa associado a extensao.
    // Retorna um valor > 32 em caso de sucesso (convencao antiga da API).
    const HINSTANCE r = ShellExecuteW(nullptr, L"open", arquivo.wstring().c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    if (reinterpret_cast<INT_PTR>(r) <= 32)
    {
        erro = "o Windows nao encontrou um programa para abrir o arquivo .svg. Abra-o manualmente: " + arquivo.string();
        return false;
    }
    return true;
#else
    return executarAbridor(arquivo.string(), erro);
#endif
}

bool abrirPastaDoArquivo(const std::filesystem::path &arquivo, std::string &erro)
{
    erro.clear();
    if (!arquivoExiste(arquivo, erro))
        return false;

#if defined(_WIN32)
    // explorer.exe /select,"arquivo" abre a pasta com o arquivo ja selecionado.
    const std::wstring parametros = L"/select,\"" + arquivo.wstring() + L"\"";
    const HINSTANCE r = ShellExecuteW(nullptr, L"open", L"explorer.exe", parametros.c_str(), nullptr, SW_SHOWNORMAL);
    if (reinterpret_cast<INT_PTR>(r) <= 32)
    {
        erro = "nao foi possivel abrir o Explorador de Arquivos.";
        return false;
    }
    return true;
#else
    return executarAbridor(arquivo.parent_path().string(), erro);
#endif
}

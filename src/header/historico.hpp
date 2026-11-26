#pragma once
#include <iostream>
#include <string>
#include <vector>
#include "tarefa.hpp"

enum class TipoEvento
{
    CHEGADA,
    TERMINO,
    PRAZO_PERDIDO,
    SORTEIO
}; // eventos a serem mostrados no Gantt

// evento relevante para o Gantt (chegada, termino, prazo perdido) no instante do tick
struct EventoGantt
{
    int tick;
    std::string idTarefa; // ID (string) da tarefa a que o evento se refere
    TipoEvento tipo;
};

// fotografia do estado do simulador em determinado tick

struct EstadoCPU
{ // salva dados da CPU sem precisar se preocupar com ponteiros
    int id;
    std::string idTarefaAtual = ""; // id (string) da tarefa executando na CPU; "" (vazio) se nao tiver tarefa

    bool ligado = true;
    bool emUso = false;

    int tempoDesligado = 0;
};

/*exemplo:
EstadoCPU cpuSalva;

cpuSalva.id = 0;
cpuSalva.idTarefaAtual = "T5";
cpuSalva.ligado = true;
cpuSalva.emUso = true;
cpuSalva.tempoDesligado = 0;
*/

struct EstadoSistema // salva o estado do sistema em determinado tick, para permitir retroceder o tempo da simulacao
{
    int tick = 0;

    std::vector<Tarefa> tarefas;
    std::vector<EstadoCPU> cpus;
    std::vector<EventoGantt> eventos; // eventos ate este tick (restaurados ao retroceder)
    std::vector<std::string> filaDeProntas; // ids (string) das tarefas prontas

    int quantum = 0;
    int quantidadeCPUs = 0;
    std::string algoritmo = "RM";
};
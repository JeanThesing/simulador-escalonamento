#pragma once
#include <iostream>
#include "tarefa.hpp"
#include "cpu.hpp"
#include "escalonador.hpp"
#include "escalonadorRm.hpp"
#include "escalonadorEdf.hpp"
#include "registroEscalonadores.hpp"
#include <vector>
#include <string>
#include <memory>
#include "historico.hpp"

// Dados que podem ser alterados no editor de tarefas
struct EdicaoTarefa
{
    EstadoTarefa estado;
    int tempoRestante;
    int ingresso;
    int duracao;
    int periodo;
    int prazo;
    std::string cor;
};

// Relogio global do sistema simulado (requisito 1.1). A passagem do tempo e discreta, em ticks,
// e nao esta atrelada ao tempo real: o simulador pode avancar ou voltar o tick sem esperar.
// Fica neste arquivo porque so o Simulador o usa e a classe e pequena (metodos inline).
class Relogio
{
private:
    int tick = 0;

public:
    void incrementa() { tick++; }                // avanca um tick (usado em avancaTick)
    int getTick() const { return tick; }
    void setTick(int novoTick) { tick = novoTick; } // usado ao retroceder, para restaurar o tick salvo
};

/*No entanto, com objetivo de terminar a simulação, assume-se que uma
tarefa periódica termina após ela ter executado 10 vezes.*/
// somente tarefas periodicas

// NUM DE PROCESSADORES NA SIMULACAO DEVEM SER ENTRE (valores entre 1 e N)
class Simulador
{
private:
    std::vector<EstadoSistema> historico; // historico do sistema
    int qtde_cpus = 1;
    int quantum;
    std::unique_ptr<Escalonador> escalonador;
    std::string algoritmo_escalonamento = "";
    // algoritmo de escalonamento a ser usado
    Relogio relogio = Relogio();
    std::vector<Tarefa> tarefas;                         // todas as tarefas
    std::vector<CPU> cpus;                               // todas as cpus
    std::vector<std::string> filaDeProntas;              // fila com os ids (string) das tarefas prontas (vector para poder ordenar as tarefas de acordo com o algoritmo de escalonamento)
    std::vector<std::vector<std::string>> historicoGantt; // historicoGantt[tick][cpu] = id da tarefa ("" = CPU sem tarefa)
    void salvarTickGantt();
    void atualizarHistoricoAtual();
    // Quando o vector 'tarefas' muda (adicionar/remover/ordenar), os ponteiros Tarefa* guardados
    // nas CPUs deixam de valer. Estes dois metodos guardam o id da tarefa de cada CPU antes da
    // mudanca e reapontam as CPUs para os novos objetos depois dela.
    std::vector<std::string> idsTarefasNasCPUs() const;
    void religarCPUs(const std::vector<std::string> &idsPorCpu);
    // Inicio de cada tick (e tick 0): libera as instancias cujo instante NOMINAL de ativacao chegou
    // e promove as instancias pendentes cuja anterior ja terminou. Registra os eventos de CHEGADA.
    void liberarTarefas(int tick);
    // Substitui o ultimo snapshot do historico pelo estado atual (mudancas manuais no tick atual).
    void regravarHistoricoAtual();
    std::vector<Tarefa> tarefasIniciais; // tarefas lidas do arquivo de configuracao
    std::vector<EventoGantt> eventos;    // eventos a serem mostrados no Gantt (chegada, termino, prazo perdido) no instante do tick

public:
    Simulador(int qtde_cpus, int quantum, std::string algoritmo_escalonamento);
    ~Simulador();

    void criaCPUS();
    void criaEscalonador();
    void criaTarefas();
    void definirTarefas(const std::vector<Tarefa>& tarefas);

    void definirAlgoritmo(const std::string& algoritmo);
    void definirQuantidadeCPUs(int quantidade);
    void definirQuantum(int quantum);
    // Permite editar uma tarefa no estado atual; retorna false se a alteração for inválida.
    bool editarTarefa(const std::string &id, const EdicaoTarefa &edicao, std::string &erro);
    // Adiciona uma tarefa nova durante (ou antes de) a simulacao; false + 'erro' se for invalida.
    bool adicionarTarefa(const std::string &id, const std::string &cor, int ingresso, int duracao,
                         int periodo, int prazo, std::string &erro);
    // Remove uma tarefa que ainda nao foi ativada; false + 'erro' explicando o motivo se nao der.
    bool removerTarefa(const std::string &id, std::string &erro);
    // Substitui TODA a configuracao (algoritmo, quantum, CPUs e tarefas) e reinicia a simulacao.
    // Usado ao carregar outro arquivo de configuracao sem fechar o programa.
    void reconfigurar(int qtdeCpus, int quantum, const std::string &algoritmo,
                      const std::vector<Tarefa> &tarefas);
    int getQuantum() const { return quantum; }
    int getQuantidadeCPUs() const { return qtde_cpus; }

    void avancaTick();
    void retrocedeTick();         // funcionara com base no historico do sistema (a ser implementado)
    void atualizaFilaDeProntas(); // atualiza a fila de tarefas prontas de acordo com o algoritmo de escalonamento
    void escalonarCPUs(); // seleciona as tarefas a serem executadas nas cpus
    void executarSimulacao();
    void salvaHistoricoTick();

    int getTickAtual() const;
    const std::vector<std::vector<std::string>> &getHistoricoGantt() const;
    const std::vector<EstadoSistema> &getHistorico() const { return historico; }
    // O histórico terá esta estrutura: historicoGantt[tick][idCPU] = id (string) da tarefa executada
    // ("" = CPU ociosa). Por exemplo:
    // {
    //     {"",   ""  }, // Tick 0: ambas ociosas
    //     {"T1", ""  }, // Tick 1: CPU 0 executou a tarefa T1
    //     {"T1", "T2"}  // Tick 2: CPU 0 executou T1; CPU 1 executou T2
    // }

    // Ids das tarefas na fila de prontas global (debugger - requisito 1.5.1)
    const std::vector<std::string> &getFilaDeProntas() const { return filaDeProntas; }
    const std::vector<CPU> &getCPUs() const;
    const std::vector<Tarefa> &getTarefas() const;
    const std::vector<EventoGantt> &getEventos() const { return eventos; }
    const std::string &getAlgoritmo() const { return algoritmo_escalonamento; } // usado no titulo do Gantt exportado

    void reiniciar();

    // executar sozinho tudo
    bool todasTerminadas() const;                   // true se nenhuma tarefa tem mais ativacoes a fazer
    bool executarCompleto(int limiteTicks = 10000); // roda ate o fim; false se estourou o limite
};

// fila de prontos
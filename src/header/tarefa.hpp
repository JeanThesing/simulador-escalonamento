#pragma once
#include <iostream>
#include <string>
#include <vector>

enum class EstadoTarefa
{
    NOVA,       // ainda n foi ativada nenhuma vez
    PRONTA,     // esta na fila de prontas esperando cpu
    EXECUTANDO, // esta executando
    SUSPENSA,
    AGUARDANDO, //(tarefa terminou a execucao, mas ainda nao atingiu o limite de execucoes, entao vai aguardar o proximo tick de ativacao)
    TERMINADA   // completou as 10 execucoes
};

// ---------------------------------------------------------------------------------------------
// IDs de tarefa sao STRINGS (ex.: "T1", "SENSOR_A", "BS01"). Estas duas funcoes concentram as
// regras sobre IDs para que leitor de arquivo, simulador e interface tratem todos igual.
// ---------------------------------------------------------------------------------------------

// Normaliza um ID digitado/lido: remove espacos nas pontas e converte para MAIUSCULAS.
// Por que maiusculas: o requisito 3.3.2 manda tratar strings do arquivo sem diferenciar
// maiusculas/minusculas, entao "t1" e "T1" sao o MESMO ID (a comparacao com == passa a bastar).
std::string normalizarId(const std::string &id);

// Ordem "natural" dos IDs, usada para ordenar as tarefas (Gantt: ID menor perto do eixo X).
// Numeros dentro do texto sao comparados pelo valor, entao "T2" < "T10" (ordem alfabetica pura
// colocaria "T10" antes de "T2"). IDs puramente numericos ("2" e "10") continuam na ordem de antes.
bool idMenor(const std::string &a, const std::string &b);

// Uma ocorrencia (instancia/job) da tarefa que ja foi LIBERADA (ativada no seu instante nominal),
// mas ainda nao pode comecar porque a instancia anterior da MESMA tarefa nao terminou.
// Guarda o prazo proprio dessa instancia: o prazo conta a partir do instante em que ela foi
// ativada (enunciado, 3.3), e nao do instante em que a instancia anterior liberou a CPU.
struct InstanciaPendente
{
    int prazoAbsoluto;  // instante de liberacao + prazo relativo
    bool perdeuPrazo;   // true se o prazo desta instancia estourou enquanto ela esperava
};

class Tarefa
{
private:
    std::string id;             // identificador unico (string, sempre normalizado em MAIUSCULAS)
    int idCPU = -1;             // id do CPU atual em que a tarefa esta executando
    std::string cor = "000000"; // preto padrao
    EstadoTarefa estado = EstadoTarefa::NOVA;
    /*lista chamada TCB As informações de cada tarefa (antes, durante, depois da simulação) devem ser
    armazenadas durante a simulação em uma única estrutura de dados, p.ex., Task
    Control Block (TCB);*/
    int ingresso;      // indica o instante de tempo que a tarefa foi criada;
    int duracao;       // indica o tempo de execução da tarefa (tempo de computacao);
    int tempoRestante; // tempo restante da execucao da tarefa. Base é = duracao.
    int periodo;       /*intervalo de tempo entre as ativações da tarefa*/
    int prazo;         /*tempo maximo (relativo a ativacao) para a ocorrencia terminar*/
    /*indica o tempo máximo que uma ocorrência/execução da tarefa deve
     terminar a sua execução (deadline). O prazo começa a contar a partir do momento
     que a tarefa for ativada. Caso o tempo de execução da ocorrência/execução da tarefa
     ultrapasse o prazo (deadline), isso indica um erro e deve ser mostrado no gráfico de
     gantt. A tarefa que perdeu o prazo continua sendo executada e só termina quando o
     tempo de execução da tarefa for igual ou maior que a duração da tarefa.*/
    /*lista_eventos indica uma lista de eventos que ocorre durante a execução
    da tarefa.*/
    int prazoAbsoluto = -1;  // prazo absoluto da instancia ATIVA (instante da liberacao + prazo relativo)
    int execucoes = 0;       // a tarefa finaliza quando executa 10 vezes (por ser periodica)
    int ativacoes = 0;       // quantidade de vezes que a tarefa foi ATIVADA/liberada (cada periodo e uma)
    int proximaAtivacao = 0; // instante (tick) NOMINAL em que a proxima instancia da tarefa deve ser liberada
    bool perdeuPrazo = false; // a instancia ATIVA perdeu o prazo? (para o gantt e para a tabela)
    int prazosPerdidos = 0;   // total de prazos perdidos por TODAS as instancias (ativas ou pendentes)

    // Instancias ja liberadas (no seu instante nominal) que aguardam a instancia anterior terminar.
    // Fila FIFO: a mais antiga comeca primeiro. So existe quando a tarefa esta atrasada
    // (ex.: sobrecarga do sistema), situacao em que antes os prazos eram contados errado.
    std::vector<InstanciaPendente> pendentes;

public:
    Tarefa(
        const std::string &id,
        std::string cor,
        int ingresso, // passado pelo relogio do sistema
        int duracao,
        int periodo,
        int prazo);
    ~Tarefa();

    // Quantidade de execucoes apos a qual uma tarefa periodica termina (assumido no enunciado: 10)
    static int limiteExecucoes();

    // comportamento
    void executarTick();

    // Ja chegou a hora (nominal) de liberar uma nova instancia? Depende SO do relogio e da
    // quantidade de ativacoes ja feitas: NAO depende de a instancia anterior ter terminado,
    // porque a ativacao periodica acontece a cada "periodo" ticks aconteca o que acontecer.
    bool deveLiberar(int tick) const;
    // Libera (ativa) uma nova instancia no instante 'tick': conta a ativacao, agenda a proxima
    // liberacao nominal e calcula o prazo absoluto DESTA instancia (tick + prazo).
    // Se a tarefa nao estiver ocupada com a instancia anterior, a nova ja comeca como PRONTA;
    // senao fica na fila de pendentes.
    void liberar(int tick);
    // Existe uma instancia em andamento (pronta, executando ou suspensa)?
    bool instanciaAtiva() const;
    // Promove a instancia pendente mais antiga a instancia ativa (PRONTA). Retorna true se promoveu.
    bool iniciarInstanciaPendente();
    // Verifica o prazo da instancia ativa e das pendentes no instante 'tick'.
    // Retorna quantos prazos estouraram AGORA (cada um e sinalizado uma unica vez).
    int verificarPrazos(int tick);

    // Getters de configuração (imutável)
    const std::string &getId() const;
    const std::string &getCor() const;
    int getIngresso() const;
    int getDuracao() const;
    int getPeriodo() const;
    int getPrazo() const;

    // Getters de estado de execução
    //  estado
    EstadoTarefa getEstado() const;
    // idcpu
    int getIdCPU() const;
    // tempo restante
    int getTempoRestante() const;
    int getPrazoAbsoluto() const;
    int getExecucoes() const;
    int getAtivacoes() const;
    bool getPerdeuPrazo() const;
    int getPrazosPerdidos() const;
    int getInstanciasPendentes() const; // quantas instancias esperam a anterior terminar
    int getProximaAtivacao() const;

    // --- Setters: somente o que realmente muda de fora ---

    // estado
    void setEstado(EstadoTarefa estado);

    // idcpu
    void setIdCPU(int idCPU);

    // tempo restante
    void setTempoRestante(int tempoRestante);

    // cor
    void setCor(const std::string &cor);

    // ingresso
    void setIngresso(int ingresso);

    // duracao
    void setDuracao(int duracao);

    // periodo
    void setPeriodo(int periodo);

    // prazo
    void setPrazo(int prazo);

    // prazo absoluto
    void setPrazoAbsoluto(int prazoAbsoluto);

    // proxima ativacao
    void setProximaAtivacao(int proximaAtivacao);
};

/*
Tempo de chegada (Arrival Time ai): instante em que o escalonador toma conhecimento de uma nova ativação da tarefa.

Tempo de liberação (Release Time ri): instante em que essa ativação é inserida na fila de Prontos, ficando disponível para ser escolhida pelo escalonador.


Release Jitter (Ji), que representa a variação máxima dos tempos de liberação
*/

/*
Chegada: o sistema sabe que a tarefa precisa executar
Liberação: a tarefa está pronta e pode disputar a CPU
Início: a tarefa efetivamente recebe a CPU
*/

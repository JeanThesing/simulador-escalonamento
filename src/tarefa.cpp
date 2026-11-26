#include "header/tarefa.hpp"
#include <algorithm>
#include <cctype>
#define LIMITE_EXECUCOES 10
using namespace std;

int Tarefa::limiteExecucoes() { return LIMITE_EXECUCOES; }

/*===============================================================================================*/
// Regras sobre IDs (string)

string normalizarId(const string &id)
{
    // remove espacos/tabs/CR nas pontas
    size_t inicio = id.find_first_not_of(" \t\r\n");
    if (inicio == string::npos)
        return "";
    size_t fim = id.find_last_not_of(" \t\r\n");
    string r = id.substr(inicio, fim - inicio + 1);

    // maiusculas: "t1" e "T1" sao o mesmo ID (requisito 3.3.2)
    transform(r.begin(), r.end(), r.begin(),
              [](unsigned char c)
              { return static_cast<char>(toupper(c)); });
    return r;
}

bool idMenor(const string &a, const string &b)
{
    size_t i = 0, j = 0;
    while (i < a.size() && j < b.size())
    {
        const bool numA = isdigit(static_cast<unsigned char>(a[i])) != 0;
        const bool numB = isdigit(static_cast<unsigned char>(b[j])) != 0;

        if (numA && numB)
        {
            // Compara a sequencia inteira de digitos pelo VALOR numerico (sem converter para int,
            // para nao estourar com IDs longos): ignora zeros a esquerda, o mais curto e menor,
            // com o mesmo tamanho vale a ordem lexicografica.
            size_t fi = i, fj = j;
            while (fi < a.size() && isdigit(static_cast<unsigned char>(a[fi])))
                fi++;
            while (fj < b.size() && isdigit(static_cast<unsigned char>(b[fj])))
                fj++;
            size_t zi = i, zj = j;
            while (zi + 1 < fi && a[zi] == '0')
                zi++;
            while (zj + 1 < fj && b[zj] == '0')
                zj++;
            const size_t tamA = fi - zi, tamB = fj - zj;
            if (tamA != tamB)
                return tamA < tamB;
            const int cmp = a.compare(zi, tamA, b, zj, tamB);
            if (cmp != 0)
                return cmp < 0;
            i = fi;
            j = fj;
        }
        else
        {
            // texto comum: compara caractere a caractere sem diferenciar maiusculas
            const int ca = toupper(static_cast<unsigned char>(a[i]));
            const int cb = toupper(static_cast<unsigned char>(b[j]));
            if (ca != cb)
                return ca < cb;
            i++;
            j++;
        }
    }
    // Um e prefixo do outro: o mais curto vem primeiro. Se forem equivalentes, desempata pelo
    // texto bruto, so para a ordem ser sempre deterministica.
    const bool restoA = i < a.size(), restoB = j < b.size();
    if (restoA != restoB)
        return !restoA;
    return a < b;
}

/*===============================================================================================*/

// builder
Tarefa::Tarefa(const string &id,
               string cor,
               int ingresso,
               int duracao,
               int periodo,
               int prazo)
{
    this->id = normalizarId(id);
    this->cor = cor;
    this->ingresso = ingresso;
    this->proximaAtivacao = ingresso; // a primeira liberacao acontece no instante de ingresso
    this->duracao = duracao;
    this->tempoRestante = duracao;
    this->periodo = periodo;
    this->prazo = prazo;
    this->estado = EstadoTarefa::NOVA;
    this->idCPU = -1;
}

Tarefa::~Tarefa() {}

// comportamento
void Tarefa::executarTick()
{
    if (estado != EstadoTarefa::EXECUTANDO || tempoRestante <= 0)
        return; // se a tarefa não estiver em execução ou já tiver terminado, não faz nada

    tempoRestante--; // diminui o tempo restante da tarefa a cada tick

    // se o tempo restante for 0, a tarefa terminou a execução e deve ser marcada como AGUARDANDO ou TERMINADA (se completou todas as 10)
    if (tempoRestante == 0)
    {
        execucoes++;
        idCPU = -1; // a tarefa terminou de executar, entao nao esta mais em nenhuma cpu

        if (execucoes >= LIMITE_EXECUCOES)
            estado = EstadoTarefa::TERMINADA; // tarefa atingiu o limite de execucoes (10)
        else
            estado = EstadoTarefa::AGUARDANDO; //(tarefa terminou a execucao, mas ainda nao atingiu o limite de execucoes, entao vai aguardar o proximo tick de ativacao)
    }
}

// ---------------------------------------------------------------------------------------------
// CORRECAO DO SISTEMA DE PRAZOS (deadline)
//
// Antes: uma nova instancia so era ativada quando a anterior terminava, e o prazo dela era contado
// a partir desse instante ATRASADO. Em sobrecarga isso escondia as perdas de prazo (cada instancia
// atrasada ganhava um prazo "novo e cheio") e a chegada aparecia no Gantt fora do instante real.
//
// Agora: a ativacao periodica e NOMINAL. A cada "periodo" ticks (ingresso, ingresso+periodo, ...)
// uma nova instancia e liberada, com prazo absoluto = instante da ativacao + prazo. Se a instancia
// anterior ainda nao terminou, a nova espera na fila de pendentes (a mesma tarefa nao executa em
// duas CPUs ao mesmo tempo), mas o prazo dela JA esta correndo e e verificado a cada tick.
// ---------------------------------------------------------------------------------------------

bool Tarefa::deveLiberar(int tick) const
{
    if (periodo <= 0) // aperiódica (0) ou erro (<0): o aviso é dado na leitura do arquivo
        return false;

    // A tarefa periodica e ativada no maximo 10 vezes (no enunciado, ela "termina" apos 10 execucoes).
    // Conta ativacoes (e nao execucoes) porque, com atraso, a instancia k pode ser liberada antes
    // da instancia k-1 terminar de executar.
    if (ativacoes >= LIMITE_EXECUCOES)
        return false;

    // >= em vez de == para nao perder a liberacao caso o usuario altere o periodo/ingresso no meio da simulacao
    return tick >= proximaAtivacao;
}

bool Tarefa::instanciaAtiva() const
{
    return estado == EstadoTarefa::PRONTA ||
           estado == EstadoTarefa::EXECUTANDO ||
           estado == EstadoTarefa::SUSPENSA;
}

void Tarefa::liberar(int tick)
{
    ativacoes++;
    proximaAtivacao += periodo; // proximo instante NOMINAL (nao depende de quando esta instancia terminar)

    // Toda instancia entra na fila com o prazo proprio; se a tarefa estiver livre ela e promovida
    // na mesma hora, senao espera a anterior terminar.
    pendentes.push_back({tick + prazo, false});
    iniciarInstanciaPendente();
}

bool Tarefa::iniciarInstanciaPendente()
{
    // Nao troca de instancia enquanto a anterior esta em andamento, nem depois de TERMINADA.
    if (pendentes.empty() || instanciaAtiva() || estado == EstadoTarefa::TERMINADA)
        return false;

    const InstanciaPendente proxima = pendentes.front();
    pendentes.erase(pendentes.begin()); // FIFO: a instancia mais antiga comeca primeiro

    tempoRestante = duracao;
    prazoAbsoluto = proxima.prazoAbsoluto;
    perdeuPrazo = proxima.perdeuPrazo; // pode ja ter perdido o prazo esperando na fila
    idCPU = -1;
    estado = EstadoTarefa::PRONTA; // tarefa esta pronta (entra na fila de prontas)
    return true;
}

int Tarefa::verificarPrazos(int tick)
{
    int novos = 0;

    // Instancia ativa: perde o prazo se, no instante do prazo absoluto, ainda falta executar algo.
    // (terminar EXATAMENTE no prazo nao e perda: o termino acontece no fim do tick anterior)
    if (instanciaAtiva() && tempoRestante > 0 && !perdeuPrazo &&
        prazoAbsoluto >= 0 && tick >= prazoAbsoluto)
    {
        perdeuPrazo = true;
        prazosPerdidos++;
        novos++;
    }

    // Instancias que ainda esperam na fila tambem tem prazo correndo.
    for (InstanciaPendente &p : pendentes)
    {
        if (!p.perdeuPrazo && tick >= p.prazoAbsoluto)
        {
            p.perdeuPrazo = true;
            prazosPerdidos++;
            novos++;
        }
    }
    return novos;
}

/*===============================================================================================*/
// Getters de config imutavel
const string &Tarefa::getId() const { return id; }

const string &Tarefa::getCor() const { return cor; }

int Tarefa::getIngresso() const { return ingresso; }

int Tarefa::getDuracao() const { return duracao; }

int Tarefa::getPeriodo() const { return periodo; }

int Tarefa::getPrazo() const { return prazo; }

// getters de estado de execucao
EstadoTarefa Tarefa::getEstado() const { return estado; }

int Tarefa::getIdCPU() const { return idCPU; }

int Tarefa::getTempoRestante() const { return tempoRestante; }

int Tarefa::getPrazoAbsoluto() const { return prazoAbsoluto; }

int Tarefa::getExecucoes() const { return execucoes; }

int Tarefa::getAtivacoes() const { return ativacoes; }

bool Tarefa::getPerdeuPrazo() const { return perdeuPrazo; }

int Tarefa::getPrazosPerdidos() const { return prazosPerdidos; }

int Tarefa::getInstanciasPendentes() const { return static_cast<int>(pendentes.size()); }

int Tarefa::getProximaAtivacao() const { return proximaAtivacao; }

// setters de estado de execucao
void Tarefa::setEstado(EstadoTarefa estado) { this->estado = estado; }

void Tarefa::setIdCPU(int idCPU) { this->idCPU = idCPU; }

void Tarefa::setTempoRestante(int tempoRestante) { this->tempoRestante = tempoRestante; }

// Setters das características (usados pelo editor de tarefas; a validação é feita em Simulador::editarTarefa)
void Tarefa::setCor(const string &cor) { this->cor = cor; }

void Tarefa::setIngresso(int ingresso) { this->ingresso = ingresso; }

void Tarefa::setDuracao(int duracao) { this->duracao = duracao; }

void Tarefa::setPeriodo(int periodo) { this->periodo = periodo; }

void Tarefa::setPrazo(int prazo) { this->prazo = prazo; }

void Tarefa::setPrazoAbsoluto(int prazoAbsoluto) { this->prazoAbsoluto = prazoAbsoluto; }

void Tarefa::setProximaAtivacao(int proximaAtivacao) { this->proximaAtivacao = proximaAtivacao; }

#pragma once
#include <string>
#include <utility>
#include <vector>
#include <deque>

enum class EstadoTarefa
{
	NOVA, //estado inicial
	PRONTA,
	EXECUTANDO,
	SUSPENSA, //quando a tarefa nao esta disponivel ou seja nao teve o ingresso ou a proxima liberacao ainda
	DEADLINE_PERDIDA, //estado temporario para tratar de quando passa do prazo
	TERMINADA
};

enum class TipoTarefa
{
	PERIODICA,
	APERIODICA,
	ESPORADICA
};

enum class TipoServidor
{
	NENHUM,
	BS,
	PS,
	DS,
	SS
};

enum class TipoAlgoritmo
{
	RATE_MONOTONIC,
	EARLIEST_DEADLINE_FIRST,
	OUTRO
};

// Struct para as instancias das tarefas esporadicas
struct InstanciaEsporadica
{
	int liberacao;
	int tempoRestante;
	int proximoDeadline;
	bool deadlinePerdida;
};

struct SnapshotTarefaMotor
{
	int tempoRestante; //duracao total menos quanto ja executou
	int proximoDeadline;
	int proximaLiberacao;
	int deadlinesPerdidas;
	int tempoEspera; //tempo pronta e nao executando
	EstadoTarefa estado;
	int quantidadeExecucoes; //usado para controlar quando alcanca 10 execucoes e termina
	int ultimaCPUExecutada; //id da ultima CPU pra ver se foi preemptada 

	// Informacoes pertinentes aos servidores

	int capacidadeAtual;
	std::string idTarefaAtendida;
	std::vector<std::pair<int, int>> reposicoesAgendadas;

	// Informacoes para servidores esporadicos (SS)

	int inicioIntervaloAtivo;
	int consumoIntervaloAtual;

	// Informacoes para tarefas aperiodicas

	int indiceEventoEsporadico;
	std::deque<InstanciaEsporadica> filaInstanciasEsporadicas;	// Parte dinamica sobre as instancias esporadicas
};

class Tarefa
{
private:
	static int idPronto;

	//estaticos
	std::string id;
	int duracao;
	int periodo;
	int prazo;
	int ingresso;
	short int prioridade;
	std::string cor;
	int numAleatorio = 0; //usado no desempate

	bool tarefaServidor;
	TipoServidor tipoServidor;

	TipoTarefa periodicidade;

	// Parte estaticas dos instantes das tarefas esporadicas
	std::vector<int> instantesEsporadicos; // Não deve ser referência

	//dinamicos
	SnapshotTarefaMotor snapshot;

public:
	Tarefa(); //construtora inicia tudo com -1, usado para quando nao houve tarefas para executar
	// Tarefa periodica e aperiodica
	Tarefa(std::string id, int duracao, int periodo, int prazo, int ingresso, short int prioridadeEstatica, std::string cor);
	// Tarefa esporadica
	Tarefa(std::string id, int duracao, int periodo, int prazo, int ingresso, short int prioridadeEstatica, std::string cor, std::vector<int>& insEsporad);
	Tarefa(int valorMaximo); //inicia com valores aleatorios, valorMaximo eh usado para definir o ingresso maximo

	void inicializacaoGenerica(std::string id, int duracao, int periodo, int prazo, int ingresso, short int prioridadeEstatica, std::string cor);

	~Tarefa();
	void resetaTarefa();
	void preparaProximaExecucao(int tickAtual);
	void geraNumeroAleatorio();
	void resetaCor();

	// Funcao que acessa os instantes esporadicos (Importante!!)
	int getProximoInstanteEsporadico();

	//sobrecargas para modificar facilmente
	void operator--(int)
	{
		snapshot.tempoRestante--;
		if (!snapshot.filaInstanciasEsporadicas.empty())
			snapshot.filaInstanciasEsporadicas.front().tempoRestante = snapshot.tempoRestante;
	}
	void operator++(int) { snapshot.quantidadeExecucoes++; }
	void operator++() { snapshot.deadlinesPerdidas++; }
	void operator+=(int tempo) { snapshot.tempoEspera += tempo; }

	//gets e sets
	std::string getId() const { return id; }
	void setID(std::string id) { this->id = id; }
	int getDuracao() const { return duracao; }
	int getPeriodo() const { return periodo; }
	int getPrazo() const { return prazo; }
	int getIngresso() const { return ingresso; }
	short int getPrioridade() const { return prioridade; }
	void setPrioridade(short int prioridade) { this->prioridade = prioridade; }
	int getTempoRestante() const { return snapshot.tempoRestante; }
	void setTempoRestante(int tempo) { snapshot.tempoRestante = tempo; }
	int getProximoDeadline() const { return snapshot.proximoDeadline; }
	int getProximaLiberacao() const { return snapshot.proximaLiberacao; }
	int getDeadlinesPerdidas() const { return snapshot.deadlinesPerdidas; }
	int getTempoEspera() const { return snapshot.tempoEspera; }
	int getQuantidadeExecucoes() const { return snapshot.quantidadeExecucoes; }
	EstadoTarefa getEstado() const { return snapshot.estado; }
	SnapshotTarefaMotor getSnapshot() const { return snapshot; }
	const std::string& getCor() const { return cor; }
	void setCor(const std::string& novaCor) { cor = novaCor; }
	void setEstado(EstadoTarefa estado) { snapshot.estado = estado; }
	void setIngresso(int ing) { ingresso = ing; }
	void setDuracao(int dura) { duracao = dura; }
	void setPrazo(int praz) { prazo = praz; }
	int getNumAleatorio() const { return numAleatorio; }


	// Funcoes do projeto B
	void setPeriodo(int per);
	TipoTarefa getPeriodicidade() const { return periodicidade; }
	bool restaInstantes() const;
	std::string getInstantesEsporadicosString() const;
	bool ehServidor() const { return tarefaServidor; }
	TipoServidor getTipoServidor() const { return tipoServidor; }
	void setCapacidadeAtual(int capas) { snapshot.capacidadeAtual = capas; }
	int getCapacidadeAtual() const { return snapshot.capacidadeAtual; }
	void setIdTarefaAtendida(std::string idTarefa) { snapshot.idTarefaAtendida = idTarefa; }
	void aplicarReposicoes(int tickAtual);
	void agendarReposicao(int instante, int quantidade);

	std::string getIdTarefaAtendida() const { return snapshot.idTarefaAtendida; }
	int getInicioIntervaloAtivo() const { return snapshot.inicioIntervaloAtivo; }
	void setInicioIntervaloAtivo(int tick) { snapshot.inicioIntervaloAtivo = tick; }
	int getConsumoIntervaloAtual() const { return snapshot.consumoIntervaloAtual; }
	void setConsumoIntervaloAtual(int consumo) { snapshot.consumoIntervaloAtual = consumo; }

	void atualizarJanelaServidor(int tickAtual);
	int getIdPronto() const { return idPronto; }
	void incrementarIdPronto() { idPronto++; }

	void verificarChegadasEsporadicas(int tickAtual);
	bool verificarDeadlinesEsporadicas(int tickAtual);
};



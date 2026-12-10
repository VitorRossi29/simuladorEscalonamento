#include "Tarefa.hpp"
#include <random>
#include <algorithm>

int Tarefa::idPronto=0; //usado ao gerar tarefas aleatorias

Tarefa::Tarefa()
{
	inicializacaoGenerica("-1", -1, -1, -1, -1, -1, "null");
}

// Construtora para tarefas periodicas, aperiodicas e servidores
Tarefa::Tarefa(std::string id, int duracao, int periodo, int prazo, int ingresso, short int prioridadeEstatica, std::string cor)
{
	this->instantesEsporadicos.clear();
	inicializacaoGenerica(id, duracao, periodo, prazo, ingresso, prioridadeEstatica, cor);
}

// Construtora para tarefas aperiodicas
Tarefa::Tarefa(std::string id, int duracao, int periodo, int prazo, int ingresso, short int prioridadeEstatica, std::string cor, std::vector<int>& insEsporad)
{
	if (!insEsporad.empty())
		this->instantesEsporadicos = insEsporad;
	else
		this->instantesEsporadicos.clear();

	inicializacaoGenerica(id, duracao, periodo, prazo, ingresso, prioridadeEstatica, cor);
}

//gera uma tarefa com valores prontos
Tarefa::Tarefa(int ingressoMaximo)
{
	std::random_device rd; //gera uma semente utilizando o proprio hardware do sistema
	std::mt19937 gen(rd()); //inicializa o motor com a semente criada

	std::uniform_int_distribution<int> disIngresso(0, ingressoMaximo); //estabelece o intervalo possivel de ingresso
	ingresso=disIngresso(gen);

	//garante que prazo sempre eh menor que periodo e duracao sempre menor que o prazo
	std::uniform_int_distribution<int> disTempo(6, 10); 
	periodo=disTempo(gen);
	prazo=periodo-1;
	duracao=prazo-2;

	//gera 6 caracteres e usa para o codigo hexadecimal da cor
	const char caracteres[]="0123456789ABCDEF";

	std::string corAleatoria="#";
	std::uniform_int_distribution<int> disCaracter(0, 15);

	for (int i=0;i<6;i++) 
	{
		corAleatoria+=caracteres[disCaracter(gen)];
	}

	cor=corAleatoria;

	id="AT"+std::to_string(++idPronto); //garante ids diferente para todas inicialmente
	prioridade=-1; //caso o algoritmo utilize o proprio calcula

	snapshot.quantidadeExecucoes=0;
	snapshot.proximoDeadline = ingresso + prazo;
	snapshot.proximaLiberacao=ingresso;
	snapshot.deadlinesPerdidas=0;
	snapshot.tempoEspera=0;
	snapshot.tempoRestante=duracao;
	snapshot.estado=EstadoTarefa::NOVA;
}

void Tarefa::inicializacaoGenerica(std::string id, int duracao, int periodo, int prazo, int ingresso, short int prioridadeEstatica, std::string cor)
{
	this->id = id;
	this->duracao = duracao;
	this->periodo = periodo;
	this->prazo = prazo;
	this->ingresso = ingresso;
	this->prioridade = prioridadeEstatica;
	this->cor = cor;

	if (periodo > 0)
		periodicidade = TipoTarefa::PERIODICA;
	else if (periodo == 0)
		periodicidade = TipoTarefa::APERIODICA;
	else
		periodicidade = TipoTarefa::ESPORADICA;

	std::string prefixo = id.substr(0, 2);
	std::transform(prefixo.begin(), prefixo.end(), prefixo.begin(), [](unsigned char c) { return std::toupper(c); });

	if (prefixo.substr(0, 2) == "BS")
	{
		tipoServidor = TipoServidor::BS;
		tarefaServidor = true;
	}
	else if (prefixo.substr(0, 2) == "PS")
	{
		tipoServidor = TipoServidor::PS;
		tarefaServidor = true;
	}
	else if (prefixo.substr(0, 2) == "DS")
	{
		tipoServidor = TipoServidor::DS;
		tarefaServidor = true;
	}
	else if (prefixo.substr(0, 2) == "SS")
	{
		tipoServidor = TipoServidor::SS;
		tarefaServidor = true;
	}
	else
	{
		tipoServidor = TipoServidor::NENHUM;
		tarefaServidor = false;
	}

	snapshot.filaInstanciasEsporadicas.clear();

	if (periodo >= 0)	// Tarefas periodicas e aperiodicas
	{
		snapshot.proximaLiberacao = ingresso;
		snapshot.proximoDeadline = ingresso + prazo;
	}
	else // Tarefas esporadicas
	{
		if (!instantesEsporadicos.empty())
		{
			snapshot.proximaLiberacao = ingresso + instantesEsporadicos[0];
			snapshot.proximoDeadline = snapshot.proximaLiberacao + prazo;
			snapshot.indiceEventoEsporadico = 1;
			snapshot.filaInstanciasEsporadicas.push_back({
				snapshot.proximaLiberacao,
				duracao,
				snapshot.proximoDeadline,
				false
				});
		}
	}

	snapshot.quantidadeExecucoes = 0;
	snapshot.deadlinesPerdidas = 0;
	snapshot.tempoEspera = 0;
	snapshot.tempoRestante = duracao;
	snapshot.tempoRestante = duracao;
	snapshot.estado = EstadoTarefa::NOVA;

	// Servidores

	snapshot.capacidadeAtual = duracao;
	snapshot.idTarefaAtendida = "";	
	snapshot.reposicoesAgendadas.clear();

	// Servidores Esporadicos SS

	snapshot.inicioIntervaloAtivo = -1; // -1 indica que nenhum intervalo esta aberto no momento
	snapshot.consumoIntervaloAtual = 0; // acumula quantos ticks o SS gastou neste intervalo
}

Tarefa::~Tarefa()
{

}

//reseta os atributos dinamicos
void Tarefa::resetaTarefa()
{
	snapshot.tempoRestante = duracao;
	snapshot.filaInstanciasEsporadicas.clear();

	if (periodo >= 0)
	{
		snapshot.proximaLiberacao = ingresso;
		snapshot.proximoDeadline = ingresso + prazo;
	}
	else
	{
		if (!instantesEsporadicos.empty())
		{
			snapshot.proximaLiberacao = ingresso + instantesEsporadicos[0];
			snapshot.proximoDeadline = snapshot.proximaLiberacao + prazo;
			snapshot.indiceEventoEsporadico = 1;
			snapshot.filaInstanciasEsporadicas.push_back({
				snapshot.proximaLiberacao,
				duracao,
				snapshot.proximoDeadline,
				false
				});
		}
	}
	snapshot.deadlinesPerdidas = 0;
	snapshot.tempoEspera = 0;
	snapshot.quantidadeExecucoes = 0;

	// Questoes de servidores esporadicos
	snapshot.inicioIntervaloAtivo = -1;
	snapshot.consumoIntervaloAtual = 0;

	// Questoes pertinentes a tarefas aperiodicas
	snapshot.capacidadeAtual = duracao;
	snapshot.idTarefaAtendida = "";
	snapshot.reposicoesAgendadas.clear();

	snapshot.estado = EstadoTarefa::NOVA;
}

//usado quando termina uma execucao
void Tarefa::preparaProximaExecucao(int tickAtual)
{
	if (periodicidade == TipoTarefa::PERIODICA)
	{
		//reseta a duracao para proxima execucao
		snapshot.tempoRestante = duracao;

		//impede acumulo de liberacoes do passado se a tarefa esteve suspensa
		while (getProximaLiberacao() <= tickAtual)
		{
			snapshot.proximaLiberacao += periodo;
		}

		//atualiza o proximo deadline
		snapshot.proximoDeadline = snapshot.proximaLiberacao + prazo;
	}
	else if (periodicidade == TipoTarefa::ESPORADICA)
	{
		// Remove o job que acabou de concluir
		if (!snapshot.filaInstanciasEsporadicas.empty())
		{
			snapshot.filaInstanciasEsporadicas.pop_front();
		}

		// Se ha outro job ja enfileirado (ativacao que chegou enquanto a anterior rodava), assume imediatamente
		if (!snapshot.filaInstanciasEsporadicas.empty())
		{
			const auto& prox = snapshot.filaInstanciasEsporadicas.front();
			snapshot.proximaLiberacao = prox.liberacao;
			snapshot.tempoRestante = prox.tempoRestante;
			snapshot.proximoDeadline = prox.proximoDeadline;
			snapshot.estado = EstadoTarefa::PRONTA;
		}
		else if (restaInstantes())
		{
			// Ainda nao chegou a proxima ativacao: prepara o proximo instante futuro
			int proxLib = ingresso + getProximoInstanteEsporadico();
			int proxDl = (prazo > 0) ? (proxLib + prazo) : -1;
			snapshot.proximaLiberacao = proxLib;
			snapshot.tempoRestante = duracao;
			snapshot.proximoDeadline = proxDl;
			snapshot.filaInstanciasEsporadicas.push_back({ proxLib, duracao, proxDl, false });
		}
		else
		{
			snapshot.estado = EstadoTarefa::TERMINADA;
		}
	}
}

//inicializa o numero aleatorio usado pro desempate de cada tarefa
void Tarefa::geraNumeroAleatorio()
{
	std::random_device rd;
	std::mt19937 gen(rd());
	std::uniform_int_distribution<int> dis(-2000000, 2000000);
	numAleatorio=dis(gen);
}

//utiliza mesma logica da construtora aleatoria porem evita cores mais escuras sem o 0,1 e 2
void Tarefa::resetaCor()
{
	std::random_device rd;
	std::mt19937 gen(rd());

	const char caracteres[]="3456789ABCDEF";
	std::uniform_int_distribution<int> disCaracter(0, 12);

	std::string corAleatoria="#";
	for (int i=0;i<6;i++)
	{
		corAleatoria+=caracteres[disCaracter(gen)];
	}

	cor=corAleatoria;
}

int Tarefa::getProximoInstanteEsporadico()
{
	int proximoInstante = instantesEsporadicos[snapshot.indiceEventoEsporadico];
	snapshot.indiceEventoEsporadico++;
	return proximoInstante;
}

// Altera o periodo e alem disso altera o tipo da tarefa se necessario
void Tarefa::setPeriodo(int per)
{
	periodo = per;
	
	if (per > 0)
		periodicidade = TipoTarefa::PERIODICA;
	else if (per == 0)
		periodicidade = TipoTarefa::APERIODICA;
	else
		periodicidade = TipoTarefa::ESPORADICA;
}

// Verifica se ainda existem instantes nao lidos para tarefas esporadicas
bool Tarefa::restaInstantes() const
{
	if (snapshot.indiceEventoEsporadico < instantesEsporadicos.size())
		return true;
	else
		return false;
}

// Retorna string dos instantes esporadicos (geralmente usado pela TarefaGUI)
std::string Tarefa::getInstantesEsporadicosString() const
{
	std::string resultado;
	for (size_t i = 0; i < instantesEsporadicos.size(); i++)
	{
		resultado += std::to_string(instantesEsporadicos[i]);
		if (i + 1 < instantesEsporadicos.size())
		{
			resultado += ",";
		}
	}
	return resultado;
}

// Usa as reposicoes usadas
void Tarefa::aplicarReposicoes(int tickAtual)
{
	bool estavaZerado = (snapshot.capacidadeAtual == 0);

	for (auto it = snapshot.reposicoesAgendadas.begin(); it != snapshot.reposicoesAgendadas.end(); )
	{
		// it->first  = instante agendado para a reposicao
		// it->second = quantidade de ticks consumidos naquele intervalo
		if (tickAtual >= it->first)
		{
			snapshot.capacidadeAtual = std::min(duracao, snapshot.capacidadeAtual + it->second);
			it = snapshot.reposicoesAgendadas.erase(it); // remove e ja avanca para o proximo
		}
		else
		{
			++it; // ainda nao chegou a hora, apenas avanca
		}
	}

	if (snapshot.capacidadeAtual > 0 && (estavaZerado || snapshot.inicioIntervaloAtivo == -1))
	{
		snapshot.proximoDeadline = tickAtual + prazo;
	}
}

// Adiciona uma nova reposicao no vetor de reposicoes
void Tarefa::agendarReposicao(int instante, int quantidade)
{
	snapshot.reposicoesAgendadas.emplace_back(instante, quantidade);
}

void Tarefa::atualizarJanelaServidor(int tickAtual)
{
	if (ehServidor())
	{
		snapshot.capacidadeAtual = duracao;
		snapshot.proximaLiberacao = tickAtual;
		snapshot.proximoDeadline = tickAtual + prazo;
	}
}

// Enfileira novas ativacoes esporadicas que chegam exatamente em tickAtual (mesmo se a anterior ainda estiver pendente)
void Tarefa::verificarChegadasEsporadicas(int tickAtual)
{
	if (periodicidade != TipoTarefa::ESPORADICA)
		return;

	// Colocamos a condicao "<= tickAtual" apesar de ser quando chega exatamente no tickAtual
	// Se uma tarefa esporadica for adicionada no meio da simulacao com instantes anteriores ao tick
	// Precisamos colocar todos os instantes de ativação anteriores ao tick atual
	// Nos demais casos, funciona do mesmo jeito que "== tickAtual" porque
	// Se o ingresso + instante esporadico for maior que o tickAtual da falso
	while (restaInstantes() && (ingresso + instantesEsporadicos[snapshot.indiceEventoEsporadico]) <= tickAtual)
	{
		int lib = ingresso + getProximoInstanteEsporadico();
		int dl = (prazo > 0) ? (lib + prazo) : -1;

		snapshot.filaInstanciasEsporadicas.push_back({ lib, duracao, dl, false });

		// Se a fila estava vazia (tarefa estava suspensa aguardando esta ativacao), atualiza o job ativo atual
		if (snapshot.filaInstanciasEsporadicas.size() == 1)
		{
			snapshot.proximaLiberacao = lib;
			snapshot.proximoDeadline = dl;
			snapshot.tempoRestante = duracao;
			if (snapshot.estado == EstadoTarefa::SUSPENSA)
			{
				snapshot.estado = EstadoTarefa::PRONTA;
			}
		}
	}
}

// Verifica estouro de deadline de qualquer instancia esporadica pendente na fila
bool Tarefa::verificarDeadlinesEsporadicas(int tickAtual)
{
	if (periodicidade != TipoTarefa::ESPORADICA || prazo <= 0)
		return false;

	bool estourouAlguma = false;
	for (auto& inst : snapshot.filaInstanciasEsporadicas)
	{
		if (!inst.deadlinePerdida && inst.tempoRestante > 0 && tickAtual >= inst.proximoDeadline)
		{
			inst.deadlinePerdida = true;
			estourouAlguma = true;
		}
	}
	return estourouAlguma;
}
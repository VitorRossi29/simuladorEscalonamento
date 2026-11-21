#include "Tarefa.hpp"
#include <random>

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
	snapshot.proximoDeadline=ingresso+prazo;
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

	if (id.substr(0, 2) == "BS")
	{
		tipoServidor = TipoServidor::BS;
		tarefaServidor = true;
	}
	else if (id.substr(0, 2) == "PS")
	{
		tipoServidor = TipoServidor::PS;
		tarefaServidor = true;
	}
	else if (id.substr(0, 2) == "DS")
	{
		tipoServidor = TipoServidor::DS;
		tarefaServidor = true;
	}
	else if (id.substr(0, 2) == "SS")
	{
		tipoServidor = TipoServidor::SS;
		tarefaServidor = true;
	}
	else
	{
		tipoServidor = TipoServidor::NENHUM;
		tarefaServidor = false;
	}
	
	snapshot.proximaLiberacao = ingresso;
	snapshot.proximoDeadline = ingresso + prazo;
	snapshot.quantidadeExecucoes = 0;
	snapshot.deadlinesPerdidas = 0;
	snapshot.tempoEspera = 0;
	snapshot.tempoRestante = duracao;
	snapshot.estado = EstadoTarefa::NOVA;

	snapshot.capacidadeAtual = duracao;
	snapshot.idTarefaAtendida = "";	
	snapshot.reposicoesAgendadas.clear();

	snapshot.indiceEventoEsporadico = 0;
}

Tarefa::~Tarefa()
{

}

//reseta os atributos dinamicos
void Tarefa::resetaTarefa()
{
	snapshot.tempoRestante=duracao;
	
	if (periodo >= 0)
	{
		snapshot.proximaLiberacao = ingresso;
		snapshot.proximoDeadline = ingresso + prazo;
	}
	else
	{
		snapshot.proximaLiberacao = ingresso + instantesEsporadicos[0];
		snapshot.proximoDeadline = snapshot.proximaLiberacao + prazo;
	}
	snapshot.deadlinesPerdidas=0;
	snapshot.tempoEspera=0;
	snapshot.quantidadeExecucoes=0;

	snapshot.indiceEventoEsporadico = 0;

	// Questoes pertinentes a tarefas aperiodicas
	snapshot.capacidadeAtual = duracao;
	snapshot.idTarefaAtendida = "";
	snapshot.reposicoesAgendadas.clear();

	snapshot.estado=EstadoTarefa::NOVA;
}

//usado quando termina uma execucao
void Tarefa::preparaProximaExecucao(int tickAtual)
{
	//reseta a duracao para proxima execucao
	snapshot.tempoRestante=duracao;

	//impede acumulo de liberacoes do passado se a tarefa esteve suspensa
	while (getProximaLiberacao()<=tickAtual)
	{
		if(periodicidade == TipoTarefa::PERIODICA)
			snapshot.proximaLiberacao+=periodo;
		else if (periodicidade == TipoTarefa::ESPORADICA)
		{
			snapshot.proximaLiberacao = ingresso + getProximoInstanteEsporadico();
			snapshot.proximoDeadline = snapshot.proximaLiberacao + prazo;
		}
	}

	//atualiza o proximo deadline
	snapshot.proximoDeadline=snapshot.proximaLiberacao+prazo;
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

bool Tarefa::restaInstantes()
{
	if (snapshot.indiceEventoEsporadico < instantesEsporadicos.size())
		return true;
	else
		return false;
}


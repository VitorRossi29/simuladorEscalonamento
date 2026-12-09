#include "MotorSimulacao.hpp"
#include <algorithm>
#include <random>
#include <cmath>
#include "../gui/MockData.hpp"
#include "Tarefa.hpp"

//coloca a tarefa no vetor de tarefas
void MotorSimulacao::addTarefa(const Tarefa& tarefa)
{
	tarefas.push_back(tarefa);
}

//zera o tempo, limpa o historico e reseta todas as tarefas
void MotorSimulacao::resetSimulacao()
{
	tickAtual = 0;
	historicoTimeline.clear();
	aperiodicasAtendidasNoTick.clear();

	//limpa o vetor de CPUs
	todasCPUs.clear();

	//cria as CPUs de acordo com a quantidade estabelecida 
	for (int i = 0; i < quantCPUs; i++)
	{
		todasCPUs.push_back(CPU(i + 1));
	}

	for (Tarefa& tarefa : tarefas)
	{
		tarefa.resetaTarefa();
	}
}

//prepara um vetor com as tarefas mais prioritarias prontas para executar, tamanho maximo eh o numero de CPUs
std::vector<Tarefa*> MotorSimulacao::achaProxima(int quantCPUs)
{
	// Tarefas periodicas e servidores -> querem CPU
	// Tarefas aperiodicas (+ esporadicas) -> querem servidores

	// Novo passo 0

	bool temAlgumServidor = false;
	for (const Tarefa& tarefa : tarefas)
	{
		if (tarefa.ehServidor())
		{
			temAlgumServidor = true;
			break;
		}
	}

	// 1 - Formar a fila de aperiodicas
	std::vector<Tarefa*> filaProntasAperiodicas;

	std::vector<Tarefa*> filaProntasPeriodicas;

	for (Tarefa& tarefa : tarefas)
	{
		//muda o estado da tarefa se estiver pronta para executar
		// Primeiramente deixamos prontas apenas as aperiodicas
		if (tarefa.getPeriodicidade() != TipoTarefa::PERIODICA && 
			tarefa.getProximaLiberacao() <= tickAtual && tarefa.getTempoRestante() > 0)
		{
			tarefa.setEstado(EstadoTarefa::PRONTA);
			if (temAlgumServidor)
			{
				filaProntasAperiodicas.push_back(&tarefa);
			}
			else
			{
				filaProntasPeriodicas.push_back(&tarefa);
			}
		}
	}

	// Ordenamos a fila de aperiodicas/esporadicas conforme a politica interna do servidor (Secao 2.8.2):
	// - Tarefas com deadline (prazo > 0) tem prioridade e sao ordenadas por EDF (proximoDeadline).
	// - Tarefas sem deadline (prazo <= 0) sao ordenadas por FIFO (proximaLiberacao).
	std::sort(filaProntasAperiodicas.begin(), filaProntasAperiodicas.end(), [this](const Tarefa* a, const Tarefa* b)
		{
			bool aTemDeadline = (a->getPrazo() > 0);
			bool bTemDeadline = (b->getPrazo() > 0);

			// Tarefas com deadline (firmes/hard) vem antes das sem deadline (melhor esforco / FIFO)
			if (aTemDeadline != bTemDeadline)
			{
				return aTemDeadline;
			}

			// Ambas possuem deadline -> EDF (menor deadline absoluto primeiro)
			if (aTemDeadline && bTemDeadline)
			{
				if (a->getProximoDeadline() != b->getProximoDeadline())
				{
					return a->getProximoDeadline() < b->getProximoDeadline();
				}
				return desempate(a, b);
			}

			// Nenhuma possui deadline -> FIFO (menor instante de liberacao/chegada primeiro)
			if (a->getProximaLiberacao() != b->getProximaLiberacao())
			{
				return a->getProximaLiberacao() < b->getProximaLiberacao();
			}

			return desempate(a, b);
		});


	// 2 - Verificar servidores

	for (Tarefa& tarefa : tarefas)
	{
		if (tarefa.ehServidor())
		{
			tarefa.setIdTarefaAtendida("");
			if (processarEscolhaServidor(&tarefa, !filaProntasAperiodicas.empty()))
			{
				filaProntasPeriodicas.push_back(&tarefa);
			}
		}
	}

	// 3 - Tarefas peridicas colocadas na fila e ordenacao da fila

	// Adicionando as tarefas
	for (Tarefa& tarefa : tarefas)
	{
		// Adiciona as tarefas periodicas que nao sao servidores e devem estar prontas na fila
		if (!tarefa.ehServidor() && tarefa.getPeriodicidade() == TipoTarefa::PERIODICA &&
			tarefa.getProximaLiberacao() <= tickAtual && tarefa.getTempoRestante() > 0)
		{
			tarefa.setEstado(EstadoTarefa::PRONTA);
			filaProntasPeriodicas.push_back(&tarefa);
		}
	}

	// Ordenando as tarefas
	//ordena com a funcao de comparacao as tarefas mais prioritarias de forma decrescente com base no algoritmo atual utilizando funcao lambda
	if (algoritmoSelecionado == TipoAlgoritmo::RATE_MONOTONIC)
	{
		// Fila das periodicas
		std::sort(filaProntasPeriodicas.begin(), filaProntasPeriodicas.end(), [this](const Tarefa* a, const Tarefa* b)
			{
				return comparaRM(a, b);
			});
	}
	else if (algoritmoSelecionado == TipoAlgoritmo::EARLIEST_DEADLINE_FIRST)
	{
		// Fila das periodicas
		std::sort(filaProntasPeriodicas.begin(), filaProntasPeriodicas.end(), [this](const Tarefa* a, const Tarefa* b)
			{
				return comparaEDF(a, b);
			});
	}

	// 4 - Selecao final das cpus e criacao do link entre os servidores e as tarefas aperiodicas

	std::vector<Tarefa*> tarefasEscolhidas;
	aperiodicasAtendidasNoTick.clear();
	size_t indiceAperiodica = 0;

	int i = 0;
	while (tarefasEscolhidas.size() < quantCPUs && i < filaProntasPeriodicas.size()) //limita o vetor para retornar apenas a quantidade maxima de CPUs disponiveis
	{
		// Para cada iteracao, t vai ser uma das tarefas na fila de prontas periodicas
		Tarefa* t = filaProntasPeriodicas[i];

		// Coloca tarefas periodicas normais na lista sempre (se tiverem alta prioridade obviamente)
		if (!t->ehServidor())
		{
			tarefasEscolhidas.push_back(t);
			aperiodicasAtendidasNoTick.push_back(nullptr);
		}
		else // Se t for servidor...
		{
			// BS funciona como tarefa comum de menor prioridade (ocupa no maximo 1 CPU por instancia).
			// PS, DS e SS gerenciam capacidade global individual que pode ser consumida em varias CPUs ao mesmo tempo.
			int capacidadeDisponivel = (t->getTipoServidor() == TipoServidor::BS)
				? 1
				: t->getCapacidadeAtual();

			int cpusAtendidasPorEsteServidor = 0;

			// Testa se existem tarefas aperiodicas ainda nao atendidas e se ha capacidade/CPUs disponiveis
			while (tarefasEscolhidas.size() < quantCPUs &&
				indiceAperiodica < filaProntasAperiodicas.size() &&
				cpusAtendidasPorEsteServidor < capacidadeDisponivel)
			{
				Tarefa* aperiodica = filaProntasAperiodicas[indiceAperiodica];

				// Associa o servidor a tarefa aperiodica
				if (cpusAtendidasPorEsteServidor == 0)
				{
					t->setIdTarefaAtendida(aperiodica->getId());
				}

				tarefasEscolhidas.push_back(t);
				aperiodicasAtendidasNoTick.push_back(aperiodica);

				indiceAperiodica++;
				cpusAtendidasPorEsteServidor++;
			}

			if (cpusAtendidasPorEsteServidor == 0)
			{
				// Se não existe mais aperiodicas sobrando, colocamos o servidor restante no estado de suspenso
				t->setEstado(EstadoTarefa::SUSPENSA);
			}
		}

		i++;
	}

	return tarefasEscolhidas;

	return tarefasEscolhidas;
}

//prepara um vetor com as tarefas mais prioritarias prontas para executar, tamanho maximo eh o numero de CPUs
/*
std::vector<Tarefa*> MotorSimulacao::achaProxima(int quantCPUs)
{
	std::vector<Tarefa*> filaProntasPeriodicas;
	std::vector<Tarefa*> filaProntasAperiodicas;

	// Montagem e ordenacaoda fila de aperiodicas

	//encontra a tarefa com maior prioridade que esteja pronta para executar
	for (Tarefa& tarefa:tarefas)
	{

		//muda o estado da tarefa se estiver pronta para executar
		if (tarefa.getProximaLiberacao() <= tickAtual && tarefa.getTempoRestante() > 0)
		{
			tarefa.setEstado(EstadoTarefa::PRONTA);
			if(tarefa.getPeriodicidade() == TipoTarefa::PERIODICA)
				filaProntasPeriodicas.push_back(&tarefa);
			else
				filaProntasAperiodicas.push_back(&tarefa);
		}
	}

	//ordena com a funcao de comparacao as tarefas mais prioritarias de forma decrescente com base no algoritmo atual utilizando funcao lambda
	if(algoritmoSelecionado==TipoAlgoritmo::RATE_MONOTONIC)
	{
		// Fila das periodicas
		std::sort(filaProntasPeriodicas.begin(), filaProntasPeriodicas.end(), [this](const Tarefa* a, const Tarefa* b)
		{
			return comparaRM(a, b);
		});

		// Fila das aperiodicas
		std::sort(filaProntasAperiodicas.begin(), filaProntasAperiodicas.end(), [this](const Tarefa* a, const Tarefa* b)
		{
			return comparaRM(a, b);
		});
	}

	else if(algoritmoSelecionado==TipoAlgoritmo::EARLIEST_DEADLINE_FIRST)
	{
		// Fila das periodicas
		std::sort(filaProntasPeriodicas.begin(), filaProntasPeriodicas.end(), [this](const Tarefa* a, const Tarefa* b)
		{
			return comparaEDF(a, b);
		});

		// Fila das aperiodicas
		std::sort(filaProntasAperiodicas.begin(), filaProntasAperiodicas.end(), [this](const Tarefa* a, const Tarefa* b)
		{
			return comparaRM(a, b);
		});
	}

	//limita o vetor para retornar apenas a quantidade maxima de CPUs disponiveis
	if (filaProntasPeriodicas.size()>(quantCPUs))
	{
		filaProntasPeriodicas.resize(quantCPUs);
	}

	return filaProntasPeriodicas;
}
*/

bool MotorSimulacao::processarEscolhaServidor(Tarefa* servidor, bool existeAperiodica)
{
	if (tickAtual < servidor->getIngresso())
	{
		return false;
	}
	
	switch (servidor->getTipoServidor()) {
	case TipoServidor::BS :	// BACKGROUND SERVER
		
		if (existeAperiodica)
		{
			servidor->setEstado(EstadoTarefa::PRONTA);
			return true;
		}
		else
		{
			servidor->setEstado(EstadoTarefa::SUSPENSA);
			return false;
		}
		break;

	case TipoServidor::PS :	// POLLING SERVER
		
		// Verifica se esse eh o tick em que o servidor ganha um novo periodo
		// RECARGA !!!
		if ((tickAtual - servidor->getIngresso()) % servidor->getPeriodo() == 0)
		{
			servidor->atualizarJanelaServidor(tickAtual);
		}

		// Descarta o servidor nesse tick, se nao houver tarefa aperiodica esperando
		// Ele volta a procurar tarefa no proximo tick em que renovar sua capacidade
		if (existeAperiodica == false)
		{
			servidor->setCapacidadeAtual(0);
			servidor->setEstado(EstadoTarefa::SUSPENSA);
			return false;
		}

		// Agora verifica se ele tem capacidade sobrando para executar tarefas aperiodicas
		// Se sim retorna verdadeiro!!

		if (servidor->getCapacidadeAtual() > 0)
		{
			servidor->setEstado(EstadoTarefa::PRONTA);
			return true;
		}
		else
		{
			servidor->setEstado(EstadoTarefa::SUSPENSA);
			return false;
		}
		break;

	case TipoServidor::DS :		// DEFERRABLE SERVER
		// RECARGA !! (Igual o polling)
		if ((tickAtual - servidor->getIngresso()) % servidor->getPeriodo() == 0)
		{
			servidor->atualizarJanelaServidor(tickAtual);
		}

		// Em vez de resetar a capacidade se estiver sem aperiodicas, ele mantem a capacidade (wow)
		if (existeAperiodica && servidor->getCapacidadeAtual() > 0)
		{
			servidor->setEstado(EstadoTarefa::PRONTA);
			return true;
		}
		else
		{
			servidor->setEstado(EstadoTarefa::SUSPENSA);
			return false;
		}

		break;
	case TipoServidor::SS :			// SPORADIC SERVER
		
		// RECARGA FRACIONADA!
		servidor->aplicarReposicoes(tickAtual);

		if (existeAperiodica && servidor->getCapacidadeAtual() > 0)
		{
			servidor->setEstado(EstadoTarefa::PRONTA);
			return true;
		}
		else		// Nao perde o "saldo computacional" se nao tiverem aperiodicas
		{
			servidor->setEstado(EstadoTarefa::SUSPENSA);
			return false;
		}

		break;
	default:
		return false;
		break;
	}

	return false;
}

Historico MotorSimulacao::passoSimulacao(std::vector<Tarefa*> tarefasMaiorPrioridade)
{
	bool numIgual=true;

	for (Tarefa& t:tarefas)
	{
		t.geraNumeroAleatorio();
	}

	//garante numeros aleatorios diferentes para todas as tarefas
	while (numIgual)
	{
		numIgual=false;
		for (Tarefa& t:tarefas)
		{
			for (Tarefa& t2:tarefas)
			{
				if (&t!=&t2 && t.getNumAleatorio()==t2.getNumAleatorio()) //duas tarefas diferentes com num igual
				{
					t2.geraNumeroAleatorio();
					numIgual=true;
				}
			}
		}
	}

	Historico historicoAtual;
	//joga os eventos de desempate no historico e reseta depois
	historicoAtual.eventos=std::move(eventosDesempatePendentes);
	eventosDesempatePendentes.clear();

	//tarefa ingressou
	for (const Tarefa& tarefa:tarefas)
	{
		if (tarefa.getEstado()!=EstadoTarefa::TERMINADA && tarefa.getProximaLiberacao()==tickAtual)
		{
			EventoGantt ingresso;
			ingresso.tipo=TipoEvento::INGRESSO;
			ingresso.idTarefa=tarefa.getId();
			historicoAtual.eventos.push_back(ingresso);
		}
	}

	//atribuicao de CPUs
	if (tarefasMaiorPrioridade.empty())
	{
		for (int i=0;i<quantCPUs; i++)
		{
			todasCPUs[i].setTarefaAtual(nullptr); //tarefa nula na CPU
			todasCPUs[i].atualizaEstado(); //desliga CPU
		}
		historicoAtual.tarefasExecutadas.push_back(Tarefa()); //tarefa padrao para indicar que nada executou
	}
	else
	{
		// Atribuicao das cpus para as tarefas
		for (int i=0;i<quantCPUs; i++)
		{
			//protege caso haja mais CPUs que tarefa
			if (i<tarefasMaiorPrioridade.size())
			{
				todasCPUs[i].setTarefaAtual(tarefasMaiorPrioridade[i]);
				todasCPUs[i].getTarefaAtual()->setEstado(EstadoTarefa::EXECUTANDO);

				Tarefa& atual = *todasCPUs[i].getTarefaAtual();
				
				if (!atual.ehServidor())	//Tarefa nao eh servidor
				{
					atual--; //decrementa tempo restante da tarefa

					historicoAtual.tarefasExecutadas.push_back(atual);

					//ve se houve preempcao
					if (todasCPUs[i].getTarefaAnterior() != nullptr &&
						todasCPUs[i].getTarefaAtual() != todasCPUs[i].getTarefaAnterior() &&
						todasCPUs[i].getTarefaAnterior()->getTempoRestante() > 0)
					{
						historicoAtual.idTarefasPreemptadas.push_back(todasCPUs[i].getTarefaAnterior()->getId());
					}
				}
				else	// Tarefa eh servidor
				{
					// Verifica se houve preempcao, tambem
					if (todasCPUs[i].getTarefaAnterior() != nullptr &&
						!todasCPUs[i].getTarefaAnterior()->ehServidor() &&
						todasCPUs[i].getTarefaAnterior() != todasCPUs[i].getTarefaAtual() &&
						todasCPUs[i].getTarefaAnterior()->getTempoRestante() > 0)
					{
						historicoAtual.idTarefasPreemptadas.push_back(todasCPUs[i].getTarefaAnterior()->getId());
					}

					if (atual.getTipoServidor() != TipoServidor::BS)
					{
						atual.setCapacidadeAtual(atual.getCapacidadeAtual() - 1);
					}

					if (atual.getTipoServidor() == TipoServidor::SS)
					{
						if (atual.getInicioIntervaloAtivo() == -1)
						{
							atual.setInicioIntervaloAtivo(tickAtual);
						}
						// Contabiliza o consumo feito nesse instante
						atual.setConsumoIntervaloAtual(atual.getConsumoIntervaloAtual() + 1);
					}

					if (i < aperiodicasAtendidasNoTick.size() && aperiodicasAtendidasNoTick[i] != nullptr)
					{
						Tarefa* atendida = aperiodicasAtendidasNoTick[i];
						atendida->setEstado(EstadoTarefa::EXECUTANDO);
						(*atendida)--;

						//Adiciona essa taefa a lista de executadas
						// (Tarefa aperiodica que foi executada por intermedio do servidor)
						historicoAtual.tarefasExecutadas.push_back(*atendida);
					}
				}
				
			}
			//mais CPUs que tarefas
			else
			{
				todasCPUs[i].setTarefaAtual(nullptr);
				historicoAtual.tarefasExecutadas.push_back(Tarefa());
			}

			todasCPUs[i].atualizaEstado(); //liga ou desliga a CPU
		}
	}

	//atualiza o estado das tarefas e trata dos eventos quando necessario
	for (Tarefa& tarefa:tarefas)
	{
		//ignora tarefas terminadas e servidores!!
		if (tarefa.getEstado()==EstadoTarefa::TERMINADA || tarefa.ehServidor())
		{
			continue;
		}

		//verifica deadlines perdidas (apenas para tarefas que possuem deadline > 0)
		if (tarefa.getPrazo() > 0 && tarefa.getProximoDeadline() == tickAtual && tarefa.getTempoRestante() > 0)
		{
			tarefa.setEstado(EstadoTarefa::DEADLINE_PERDIDA);
			historicoAtual.idDeadlinesPerdidas.push_back(tarefa.getId());

			EventoGantt stouro;
			stouro.tipo=TipoEvento::DEADLINE_STOURO;
			stouro.idTarefa=tarefa.getId();
			historicoAtual.eventos.push_back(stouro);

			++tarefa; //incrementa numero de deadlines perdidas
		}
		//verifica conclusao do período/instancia atual
		else if (tarefa.getTempoRestante()==0)
		{
			tarefa++; //incrementa quantidade de execucoes concluidas

			// Seta azul: Registra o evento de conclusao a cada ocorrência/instância finalizada de uma tarefa
			EventoGantt conclusao;
			conclusao.tipo=TipoEvento::CONCLUSAO;
			conclusao.idTarefa=tarefa.getId();
			historicoAtual.eventos.push_back(conclusao);

			// Tarefas periodicas que nao fizeram 10 execucoes e esporadicas que ainda tem restantes (ate o limite de 100) ficam suspensas
			if ((tarefa.getPeriodicidade() == TipoTarefa::PERIODICA && tarefa.getQuantidadeExecucoes() < 10) ||
				(tarefa.getPeriodicidade() == TipoTarefa::ESPORADICA && tarefa.restaInstantes() && tarefa.getQuantidadeExecucoes() < 100))
			{
				tarefa.setEstado(EstadoTarefa::SUSPENSA);
			}
			else
			{
				tarefa.setEstado(EstadoTarefa::TERMINADA);
			}
		}
		//incrementa tempo de espera se a tarefa estiver pronta mas nao foi executada neste tick, ou seja nao esta no vetor das tarefas
		else if (tarefa.getEstado()==EstadoTarefa::PRONTA &&
			std::find(tarefasMaiorPrioridade.begin(), tarefasMaiorPrioridade.end(), &tarefa)==tarefasMaiorPrioridade.end())
		{
			tarefa+=1;
		}
	}

	//registro do historico
	historicoAtual.tempo=tickAtual;
	for (const Tarefa& tarefa:tarefas)
	{
		historicoAtual.todasTarefas.push_back(tarefa.getSnapshot());
	}

	historicoAtual.tarefas=tarefas;
	historicoTimeline.push_back(historicoAtual);

	// Responde se existem tarefas esporadicas esperando atendimento, usado no loop a baixo
	bool existeAperiodicaEsperando = false;
	for (Tarefa& aperiodica : tarefas)
	{
		if (aperiodica.getPeriodicidade() != TipoTarefa::PERIODICA &&
			aperiodica.getTempoRestante() > 0 &&
			aperiodica.getProximaLiberacao() <= tickAtual)
		{
			existeAperiodicaEsperando = true;
			break;
		}
	}

	//atualiza a tarefa quando terminar um ciclo
	for (Tarefa& tarefa:tarefas)
	{
		if (tarefa.getEstado()==EstadoTarefa::SUSPENSA && tarefa.getTempoRestante()==0)
		{
			tarefa.preparaProximaExecucao(tickAtual);
		}

		// VERIFICAR fechamento do intervalo ativo dos servidores esporadicos
		if (tarefa.getTipoServidor() == TipoServidor::SS && tarefa.getInicioIntervaloAtivo() != -1)
		{
			// Condicao para fechar intervalo ativo
			if (tarefa.getCapacidadeAtual() == 0 ||
				!existeAperiodicaEsperando)
			{
				tarefa.agendarReposicao(tarefa.getInicioIntervaloAtivo() + tarefa.getPeriodo(), tarefa.getConsumoIntervaloAtual());
				tarefa.setInicioIntervaloAtivo(-1);
				tarefa.setConsumoIntervaloAtual(0);
			}
		}
	}

	tickAtual++;

	return historicoAtual;
}

//atribui as prioridades estaticas para as tarefas
void MotorSimulacao::preparaSimulacaoRM()
{
	//ordena as tarefas do menor pro maior periodo
	std::sort(tarefas.begin(), tarefas.end(), comparaPeriodo);

	//atribui a maior prioridade para as tarefas com menor periodo
	short int i=tarefas.size();
	for(Tarefa& tarefa:tarefas)
	{
		if (tarefa.getTipoServidor() != TipoServidor::BS)
		{
			if (tarefa.getPeriodicidade() == TipoTarefa::PERIODICA)
				tarefa.setPrioridade(i--);
			else
				tarefa.setPrioridade(-1);
		}
		else		// Serviores Background sempre ficam por ultimo na escala de prioridades
		{
			tarefa.setPrioridade(0);
		}
	}
}

//calcula a utilizacao da CPU com base nas tarefas existentes
double MotorSimulacao::calculaUtilizacaoCPU() const
{
	return calculaUtilizacaoCPU(tarefas);
}

double MotorSimulacao::calculaUtilizacaoCPU(const std::vector<Tarefa>& conjunto) const
{
	double utilizacao = 0.0;

	for (const Tarefa& tarefa : conjunto)
	{
		if (tarefa.getPeriodicidade() == TipoTarefa::PERIODICA && tarefa.getTipoServidor() != TipoServidor::BS)
		{
			utilizacao += static_cast<double>(tarefa.getDuracao()) / tarefa.getPeriodo();
		}
	}

	return utilizacao;
}

//verifica a escalabilidade do conjunto de tarefas com base no algoritmo selecionado
bool MotorSimulacao::verificaEscalabilidade() const
{
	return verificaEscalabilidade(tarefas);
}

bool MotorSimulacao::verificaEscalabilidade(const std::vector<Tarefa>& conjunto) const
{
	if (conjunto.empty())
		return true;

	double Up = 0.0;
	double Us = 0.0;
	double U_ds = 0.0;
	double U_ss = 0.0;
	int qtdPeriodicas = 0;
	int qtdServidoresComOrcamento = 0;
	bool temDS = false;
	bool temSS = false;
	bool temAlgumServidor = false;
	bool temAperiodicaOuEsporadica = false;

	for (const Tarefa& tarefa : conjunto)
	{
		if (tarefa.ehServidor())
		{
			temAlgumServidor = true;

			if (tarefa.getTipoServidor() != TipoServidor::BS)
			{
				double uServ = static_cast<double>(tarefa.getDuracao()) / tarefa.getPeriodo();
				Us += uServ;
				qtdServidoresComOrcamento++;

				if (tarefa.getTipoServidor() == TipoServidor::DS)
				{
					temDS = true;
					U_ds += uServ;
				}
				else if (tarefa.getTipoServidor() == TipoServidor::SS)
				{
					temSS = true;
					U_ss += uServ;
				}
			}
		}
		else if (tarefa.getPeriodicidade() == TipoTarefa::PERIODICA)
		{
			Up += static_cast<double>(tarefa.getDuracao()) / tarefa.getPeriodo();
			qtdPeriodicas++;
		}
		else
		{
			temAperiodicaOuEsporadica = true;
		}
	}

	// Regra 1: Tarefas aperiodicas ou esporadicas exigem pelo menos um servidor no sistema
	// Professor falou que isso nao existe na verdade
	/*
	if (temAperiodicaOuEsporadica && !temAlgumServidor)
	{
		return false;
	}
	*/

	double m = static_cast<double>(quantCPUs);

	// Regra 2: EDF - Eq. [3] (teto = 1 para 1 CPU, multiplicado por m CPUs)
	if (algoritmoSelecionado == TipoAlgoritmo::EARLIEST_DEADLINE_FIRST)
	{
		return (Up + Us) <= (1.0 * m);
	}

	// Regra 3: Rate Monotonic - Formulas do Capitulo 2 multiplicadas por m CPUs
	if (algoritmoSelecionado == TipoAlgoritmo::RATE_MONOTONIC)
	{
		// Caso existam apenas servidores Background (BS) e tarefas aperiodicas
		if (qtdPeriodicas == 0 && qtdServidoresComOrcamento == 0)
		{
			return true;
		}

		// Deferrable Server (DS) - Eq. [19] (p. 53) multiplicada por m
		if (temDS)
		{
			double uOutrosServidores = Us - U_ds;
			double termoLog = (U_ds + 2.0) / (2.0 * U_ds + 1.0);
			if (termoLog <= 0.0)
				return false;

			double limiteDS = m * std::log(termoLog);
			return (Up + uOutrosServidores) <= limiteDS;
		}

		// Sporadic Server (SS) - Eq. [20] (p. 55) multiplicada por m
		if (temSS)
		{
			double uOutrosServidores = Us - U_ss;
			double limiteSS = m * std::log(2.0 / (U_ss + 1.0));
			return (Up + uOutrosServidores) <= limiteSS;
		}

		// RM puro (Eq. [2], p. 23) ou com Polling Server (p. 51): K = n + qtdPS
		int K = qtdPeriodicas + qtdServidoresComOrcamento;
		double limiteRM = m * (K * (std::pow(2.0, 1.0 / K) - 1.0));
		return (Up + Us) <= limiteRM;
	}

	return false;
}

//usado no sort em preparaSimulacaoRM
bool MotorSimulacao::comparaPeriodo(const Tarefa& a, const Tarefa& b)
{
	if (a.getPeriodo() > 0 && b.getPeriodo() > 0)
		return a.getPeriodo() < b.getPeriodo();
	else
		return a.getPeriodo() > b.getPeriodo();
}

void MotorSimulacao::executaTempoReal()
{
	bool executando=true;
	if(algoritmoSelecionado==TipoAlgoritmo::RATE_MONOTONIC)
	{
		preparaSimulacaoRM();
	}

	while(executando)
	{
		//executa um passo da simulacao
		Historico historico=passoSimulacao(achaProxima(quantCPUs));
		//verifica se todas as tarefas terminaram
		executando=false;
		for(Tarefa& tarefa:tarefas)
		{
			//Servidores funcionam diferente de tarefas de verdade
			// Eles nao tem limite de execucoes e nao terminam
			if(!tarefa.ehServidor() && tarefa.getEstado()!=EstadoTarefa::TERMINADA)
			{
				executando=true;
				break;
			}
		}
		if(getTickAtual()>10000) //interrompe se demorar demais
		{
			executando=false;
		}
	}
}

//atualmente nao utilizada, possivelmente na entrega B
//avanca ou retrocede um determinado numero de passos
void MotorSimulacao::executaPassoAPasso(int instrucao)
{
	if(instrucao>0)
	{
		//avanca um determinado numero de passos
		for(int i=0;i<instrucao;i++)
		{
			Historico historico=passoSimulacao(achaProxima(quantCPUs));
		}
	}
	else if(instrucao<0)
	{
		//retrocede um determinado numero de passos
	}
}

//reseta a simulacao a partir de um tempo especifico
void MotorSimulacao::resetaAPartirDe(int tick)
{
	//reseta completamente por ser menor igual o comeco da simulacao
	if(tick<=0)
	{
		resetSimulacao();
		return;
	}
	//tick fora do limite atual
	if(tick>=historicoTimeline.size())
	{
		return;
	}

	//restaura o estado das tarefas usando o vetor salvo no historico daquele tick
	tarefas=historicoTimeline[tick].tarefas;

	//remove do historico tudo depois do tick
	historicoTimeline.erase(historicoTimeline.begin()+tick, historicoTimeline.end());

	//altera o relogio global para o tick
	tickAtual=tick;
}

//utilizado para ordenar as tarefas em achaProxima
bool MotorSimulacao::comparaEDF(const Tarefa* a, const Tarefa* b)
{
	// Se a tarefa a for servidor Background ela deve ficar atras de todas as outras
	if (a->getTipoServidor() == TipoServidor::BS && b->getTipoServidor() != TipoServidor::BS)
	{
		return false;
	}

	if (a->getTipoServidor() != TipoServidor::BS && b->getTipoServidor() == TipoServidor::BS)
	{
		return true;
	}

	bool aTemDeadline = (a->getPrazo() > 0);
	bool bTemDeadline = (b->getPrazo() > 0);

	// Tarefas com deadline vem antes das sem deadline (melhor esforco / FIFO)
	if (aTemDeadline != bTemDeadline)
	{
		return aTemDeadline;
	}

	// Se nenhuma possui deadline, ordena por FIFO (instante de liberacao)
	if (!aTemDeadline && !bTemDeadline)
	{
		if (a->getProximaLiberacao() != b->getProximaLiberacao())
		{
			return a->getProximaLiberacao() < b->getProximaLiberacao();
		}
		return desempate(a, b);
	}

	//quem tiver o deadline mais proximo vem primeiro
	if (a->getProximoDeadline() != b->getProximoDeadline())
	{
		return a->getProximoDeadline() < b->getProximoDeadline();
	}

	//desempate
	return desempate(a, b);
}

//utilizado para ordenar as tarefas em achaProxima
bool MotorSimulacao::comparaRM(const Tarefa* a, const Tarefa* b)
{
	//quem tiver maior prioridade vem primeiro
	if (a->getPrioridade() != b->getPrioridade())
	{
		return a->getPrioridade() > b->getPrioridade();
	}

	// Caso ambas sejam aperiodicas/esporadicas sem servidor (mesma prioridade minima)
	if (a->getPeriodicidade() != TipoTarefa::PERIODICA && b->getPeriodicidade() != TipoTarefa::PERIODICA)
	{
		bool aTemDeadline = (a->getPrazo() > 0);
		bool bTemDeadline = (b->getPrazo() > 0);

		if (aTemDeadline != bTemDeadline)
			return aTemDeadline;

		if (aTemDeadline && bTemDeadline && a->getProximoDeadline() != b->getProximoDeadline())
			return a->getProximoDeadline() < b->getProximoDeadline();

		if (a->getProximaLiberacao() != b->getProximaLiberacao())
			return a->getProximaLiberacao() < b->getProximaLiberacao();
	}

	//desempate
	return desempate(a, b);
}

bool MotorSimulacao::comparaLiberacoes(const Tarefa* a, const Tarefa* b)
{
	if (a->getProximaLiberacao() != b->getProximaLiberacao())
	{
		return a->getProximaLiberacao() < b->getProximaLiberacao();
	}

	return false;
}

//utilizada quando tarefas sao igualmente prioritarias
bool MotorSimulacao::desempate(const Tarefa* a, const Tarefa* b)
{
	//condicao 1 evita preemptar mantendo a tarefa que ja esta executando
	if(a->getEstado()==EstadoTarefa::EXECUTANDO && b->getEstado()!=EstadoTarefa::EXECUTANDO)
		return true;
	else if(b->getEstado()==EstadoTarefa::EXECUTANDO && a->getEstado()!=EstadoTarefa::EXECUTANDO)
		return false;

	//condicao 2 tarefa com o menor prazo
	if(a->getPrazo()!=b->getPrazo())
	{
		if(a->getPrazo()<b->getPrazo())
			return true;
		else
			return false;
	}

	//condicao 3 tarefa com o menor ingresso
	if(a->getIngresso()!=b->getIngresso())
	{
		if(a->getIngresso()<b->getIngresso())
			return true;
		else
			return false;
	}

	//condicao 4 tarefa com a menor duracao
	if(a->getDuracao()!=b->getDuracao())
	{
		if(a->getDuracao()<b->getDuracao())
			return true;
		else
			return false;
	}

	//condicao 5 aleatorio, armazena o evento que eventualmente eh passado
	EventoGantt desempate;
	desempate.tipo=TipoEvento::SORTEIO_DESEMPATE;

	if(a->getNumAleatorio()>b->getNumAleatorio())
	{
		desempate.idTarefa=a->getId();
		eventosDesempatePendentes.push_back(desempate);
		return true;
	}
	else
	{
		desempate.idTarefa=b->getId();
		eventosDesempatePendentes.push_back(desempate);
		return false;
	}
		
}
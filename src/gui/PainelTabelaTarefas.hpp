#pragma once
#include <vector>
#include <string>
#include <utility>
#include "MockData.hpp"
#include "imgui.h"

// FORWARD DECLARATION

enum class TipoServidor;

//Classe responsavel por desenhar a tabela de tarefas cadastradas
// e o formulario de insercao ao vivo

class PainelTabelaTarefas
{
private:
	std::vector<TarefaGUI>* m_tarefasRef;
	//Ponteiro para vetor real de tarefas
	
	const std::vector<SnapshotTick>* m_historicoRef;
	const int* m_tickAtualRef;
	//Ponteiro para o snapshot de tempo 
	
	//Informacoes para inserir novas tarefas (formulario)
	int m_novoIngresso;
	int m_novaDuracao;
	int m_novoPeriodo;
	int m_novoPrazo;
	char m_novaCorBuffer[8];
	std::string m_instantesEsporadicos;
	char m_instantesCHAR[500];
	TipoServidor m_novoTipoServidor;

	std::vector < std::pair < TipoServidor, std::string >> m_tiposDeServidor;

public:

	//Associa os ponteiros do painel as estruturas ativas do GerenciadorGUI
	PainelTabelaTarefas(std::vector<TarefaGUI>* tarefas = nullptr, 
		const std::vector<SnapshotTick>* historico = nullptr,
		const int* tickAtual = 0);

	//Executa o desenho da janela sem receber parametros na chamada do laco
	bool renderizar(ImVec2 pos, ImVec2 tam);

private:
	//renderiza a tabela, snapshot encontrado eh passado para a funcao
	bool desenharTabela(const SnapshotTick* snapshotAtual);

	//renderiza os campos de entrada e o botao para adicionar tarefas
	bool desenharFormularioInsercao();

	//restaura os atributos do formulario para valores padrao apos uma insercao com sucesso
	void resetarFormulario();

	std::string proximoId();


};
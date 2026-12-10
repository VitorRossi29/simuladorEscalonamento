#include "GerenciadorGUI.hpp"

#include "MockData.hpp"
#include "imgui.h"
#include "raylib.h"
#include "../core/MotorSimulacao.hpp"

#include <algorithm>
#include <fstream>
#include <cstring>

#ifndef ImGuiCol_TabActive
#define ImGuiCol_TabActive ImGuiCol_HeaderActive
#endif

#ifndef ImGuiCol_TabUnfocused
#define ImGuiCol_TabUnfocused ImGuiCol_Header
#endif

#ifndef ImGuiCol_TabUnfocusedActive
#define ImGuiCol_TabUnfocusedActive ImGuiCol_HeaderHovered
#endif

// Definicao/Instanciacao da variavel estatica global de logs
std::vector<GerenciadorGUI::ItemLog> GerenciadorGUI::s_logs;

GerenciadorGUI::GerenciadorGUI(MotorSimulacao* motor) :
	m_motor(motor),
	fonteDados(ModoFonteDados::ENGINE_REAL),

	m_tickAtual(0),
	m_totalTicks(50),
	m_emExecucaoAuto(false),
	m_tempoAcumulado(0.0f),
	m_delayPasso(0.5f), //Tempo em segundos por tick
	m_quantidadeCPUs(2),
	m_quantum(1),
	m_modoExecucao(0),
	m_modoExecucaoAnterior(0),
	m_algoritmoSelecionado(0),
	m_algoritmo("RM"),
	caminhoArquivo(""),
	caminhoArquivoAnterior(""),

	m_quantidadeCPUsAnterior(m_quantidadeCPUs),
	m_quantumAnterior(m_quantum),
	m_algoritmoAnterior(m_algoritmoSelecionado),
	m_fonteDadosAnterior(fonteDados),
	m_algoritmoAnteriorString(m_algoritmo),

	querUtilizacao(false),
	utilizacaoCPU(0.0f),
	resetSolicitado(false),

	m_exibirConfig(true),
	m_exibirControles(true),
	m_exibirTabela(true),
	m_exibirGantt(true),
	m_exibirLogs(true),

	m_solicitarExportacao(false),

	m_painelConfig(&m_quantidadeCPUs, &m_quantum, m_algoritmo, &fonteDados, caminhoArquivo),
	m_painelControles(&m_tickAtual, &m_totalTicks, &m_emExecucaoAuto, &m_delayPasso, &m_modoExecucao, &m_algoritmoSelecionado, &m_solicitarExportacao, &resetSolicitado),
	m_painelTabela(&m_tarefas, &m_historico, &m_tickAtual),
	m_painelGantt(&m_tarefas, &m_historico, &m_tickAtual, &m_quantidadeCPUs, &m_modoExecucao)

{
}

void GerenciadorGUI::customizarEstilo()
{
	// Dark Ruda style by Raikiri from ImThemes
	ImGuiStyle& style = ImGui::GetStyle();

	style.Alpha = 1.0f;
	style.DisabledAlpha = 0.6f;
	style.WindowPadding = ImVec2(8.0f, 8.0f);
	style.WindowRounding = 0.0f;
	style.WindowBorderSize = 1.0f;
	style.WindowMinSize = ImVec2(32.0f, 32.0f);
	style.WindowTitleAlign = ImVec2(0.0f, 0.5f);
	style.WindowMenuButtonPosition = ImGuiDir_Left;
	style.ChildRounding = 0.0f;
	style.ChildBorderSize = 1.0f;
	style.PopupRounding = 0.0f;
	style.PopupBorderSize = 1.0f;
	style.FramePadding = ImVec2(4.0f, 3.0f);
	style.FrameRounding = 4.0f;
	style.FrameBorderSize = 0.0f;
	style.ItemSpacing = ImVec2(8.0f, 4.0f);
	style.ItemInnerSpacing = ImVec2(4.0f, 4.0f);
	style.CellPadding = ImVec2(4.0f, 2.0f);
	style.IndentSpacing = 21.0f;
	style.ColumnsMinSpacing = 6.0f;
	style.ScrollbarSize = 14.0f;
	style.ScrollbarRounding = 9.0f;
	style.GrabMinSize = 10.0f;
	style.GrabRounding = 4.0f;
	style.TabRounding = 4.0f;
	style.TabBorderSize = 0.0f;
	style.ColorButtonPosition = ImGuiDir_Right;
	style.ButtonTextAlign = ImVec2(0.5f, 0.5f);
	style.SelectableTextAlign = ImVec2(0.0f, 0.0f);

	style.Colors[ImGuiCol_Text] = ImVec4(0.9490196f, 0.95686275f, 0.9764706f, 1.0f);
	style.Colors[ImGuiCol_TextDisabled] = ImVec4(0.35686275f, 0.41960785f, 0.46666667f, 1.0f);
	style.Colors[ImGuiCol_WindowBg] = ImVec4(0.10980392f, 0.14901961f, 0.16862746f, 1.0f);
	style.Colors[ImGuiCol_ChildBg] = ImVec4(0.14901961f, 0.1764706f, 0.21960784f, 1.0f);
	style.Colors[ImGuiCol_PopupBg] = ImVec4(0.078431375f, 0.078431375f, 0.078431375f, 0.94f);
	style.Colors[ImGuiCol_Border] = ImVec4(0.078431375f, 0.09803922f, 0.11764706f, 1.0f);
	style.Colors[ImGuiCol_BorderShadow] = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);
	style.Colors[ImGuiCol_FrameBg] = ImVec4(0.2f, 0.24705882f, 0.28627452f, 1.0f);
	style.Colors[ImGuiCol_FrameBgHovered] = ImVec4(0.11764706f, 0.2f, 0.2784314f, 1.0f);
	style.Colors[ImGuiCol_FrameBgActive] = ImVec4(0.08627451f, 0.11764706f, 0.13725491f, 1.0f);
	style.Colors[ImGuiCol_TitleBg] = ImVec4(0.08627451f, 0.11764706f, 0.13725491f, 0.65f);
	style.Colors[ImGuiCol_TitleBgActive] = ImVec4(0.078431375f, 0.09803922f, 0.11764706f, 1.0f);
	style.Colors[ImGuiCol_TitleBgCollapsed] = ImVec4(0.0f, 0.0f, 0.0f, 0.51f);
	style.Colors[ImGuiCol_MenuBarBg] = ImVec4(0.14901961f, 0.1764706f, 0.21960784f, 1.0f);
	style.Colors[ImGuiCol_ScrollbarBg] = ImVec4(0.019607844f, 0.019607844f, 0.019607844f, 0.39f);
	style.Colors[ImGuiCol_ScrollbarGrab] = ImVec4(0.2f, 0.24705882f, 0.28627452f, 1.0f);
	style.Colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.1764706f, 0.21960784f, 0.24705882f, 1.0f);
	style.Colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.08627451f, 0.20784314f, 0.30980393f, 1.0f);
	style.Colors[ImGuiCol_CheckMark] = ImVec4(0.2784314f, 0.5568628f, 1.0f, 1.0f);
	style.Colors[ImGuiCol_SliderGrab] = ImVec4(0.2784314f, 0.5568628f, 1.0f, 1.0f);
	style.Colors[ImGuiCol_SliderGrabActive] = ImVec4(0.36862746f, 0.60784316f, 1.0f, 1.0f);
	style.Colors[ImGuiCol_Button] = ImVec4(0.2f, 0.24705882f, 0.28627452f, 1.0f);
	style.Colors[ImGuiCol_ButtonHovered] = ImVec4(0.2784314f, 0.5568628f, 1.0f, 1.0f);
	style.Colors[ImGuiCol_ButtonActive] = ImVec4(0.05882353f, 0.5294118f, 0.9764706f, 1.0f);
	style.Colors[ImGuiCol_Header] = ImVec4(0.2f, 0.24705882f, 0.28627452f, 0.55f);
	style.Colors[ImGuiCol_HeaderHovered] = ImVec4(0.25882354f, 0.5882353f, 0.9764706f, 0.8f);
	style.Colors[ImGuiCol_HeaderActive] = ImVec4(0.25882354f, 0.5882353f, 0.9764706f, 1.0f);
	style.Colors[ImGuiCol_Separator] = ImVec4(0.2f, 0.24705882f, 0.28627452f, 1.0f);
	style.Colors[ImGuiCol_SeparatorHovered] = ImVec4(0.09803922f, 0.4f, 0.7490196f, 0.78f);
	style.Colors[ImGuiCol_SeparatorActive] = ImVec4(0.09803922f, 0.4f, 0.7490196f, 1.0f);
	style.Colors[ImGuiCol_ResizeGrip] = ImVec4(0.25882354f, 0.5882353f, 0.9764706f, 0.25f);
	style.Colors[ImGuiCol_ResizeGripHovered] = ImVec4(0.25882354f, 0.5882353f, 0.9764706f, 0.67f);
	style.Colors[ImGuiCol_ResizeGripActive] = ImVec4(0.25882354f, 0.5882353f, 0.9764706f, 0.95f);
	style.Colors[ImGuiCol_Tab] = ImVec4(0.10980392f, 0.14901961f, 0.16862746f, 1.0f);
	style.Colors[ImGuiCol_TabHovered] = ImVec4(0.25882354f, 0.5882353f, 0.9764706f, 0.8f);
	style.Colors[ImGuiCol_TabActive] = ImVec4(0.2f, 0.24705882f, 0.28627452f, 1.0f);
	style.Colors[ImGuiCol_TabUnfocused] = ImVec4(0.10980392f, 0.14901961f, 0.16862746f, 1.0f);
	style.Colors[ImGuiCol_TabUnfocusedActive] = ImVec4(0.10980392f, 0.14901961f, 0.16862746f, 1.0f);
	style.Colors[ImGuiCol_PlotLines] = ImVec4(0.60784316f, 0.60784316f, 0.60784316f, 1.0f);
	style.Colors[ImGuiCol_PlotLinesHovered] = ImVec4(1.0f, 0.42745098f, 0.34901962f, 1.0f);
	style.Colors[ImGuiCol_PlotHistogram] = ImVec4(0.8980392f, 0.69803923f, 0.0f, 1.0f);
	style.Colors[ImGuiCol_PlotHistogramHovered] = ImVec4(1.0f, 0.6f, 0.0f, 1.0f);
	style.Colors[ImGuiCol_TableHeaderBg] = ImVec4(0.1882353f, 0.1882353f, 0.2f, 1.0f);
	style.Colors[ImGuiCol_TableBorderStrong] = ImVec4(0.30980393f, 0.30980393f, 0.34901962f, 1.0f);
	style.Colors[ImGuiCol_TableBorderLight] = ImVec4(0.22745098f, 0.22745098f, 0.24705882f, 1.0f);
	style.Colors[ImGuiCol_TableRowBg] = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);
	style.Colors[ImGuiCol_TableRowBgAlt] = ImVec4(1.0f, 1.0f, 1.0f, 0.06f);
	style.Colors[ImGuiCol_TextSelectedBg] = ImVec4(0.25882354f, 0.5882353f, 0.9764706f, 0.35f);
	style.Colors[ImGuiCol_DragDropTarget] = ImVec4(1.0f, 1.0f, 0.0f, 0.9f);
	style.Colors[ImGuiCol_NavHighlight] = ImVec4(0.25882354f, 0.5882353f, 0.9764706f, 1.0f);
	style.Colors[ImGuiCol_NavWindowingHighlight] = ImVec4(1.0f, 1.0f, 1.0f, 0.7f);
	style.Colors[ImGuiCol_NavWindowingDimBg] = ImVec4(0.8f, 0.8f, 0.8f, 0.2f);
	style.Colors[ImGuiCol_ModalWindowDimBg] = ImVec4(0.8f, 0.8f, 0.8f, 0.35f);
}

//Esta funcao roda uma Unica vez no inIcio da aplicacao ou quando a simulacao precisa ser totalmente restaurada
void GerenciadorGUI::inicializar()
{
	m_tickAtual = 0;
	m_totalTicks = 50;
	m_quantidadeCPUs = 2;
	m_quantum = 1;
	m_delayPasso = 0.5f;
	m_emExecucaoAuto = false;
	m_tempoAcumulado = 0.0f;

	m_quantidadeCPUsAnterior = m_quantidadeCPUs;
	m_quantumAnterior = m_quantum;
	m_algoritmoAnterior = m_algoritmoSelecionado;

	m_solicitarExportacao = false;


	m_tarefas = GeradorMock::criarTarefasIniciais();
	m_historico = GeradorMock::gerarHistoricoInicial(m_tarefas, m_totalTicks, m_quantidadeCPUs, m_quantum);

	recalcularSimulacao();
	
	customizarEstilo();
}

void GerenciadorGUI::atualizar(float deltaTime)
{
	if (m_emExecucaoAuto == false)	//Verificacao
	{
		return;
	}
	else
	{
		m_tempoAcumulado += deltaTime;	//Acumulo de tempo
		if (m_tempoAcumulado >= m_delayPasso)	//Controle Passo
		{
			m_tempoAcumulado -= m_delayPasso;	//Desacumula o tempo

			if (m_tickAtual < static_cast<int>(m_historico.size()) - 1)		//Verifica se eh o fim da simulacao
			{
				m_tickAtual++;
			}
			else      // Eh o fim da ismulacao
			{
				m_emExecucaoAuto = false;
				m_tempoAcumulado = 0.0f;
			}
		}

	}
}

void GerenciadorGUI::renderizar()
{
	int numeroTarefas = static_cast<int>(m_tarefas.size());

	float utilizacao = 0.0f;
	bool escalonavel = false;
	int totalDeadlines = 0;
	float tempoOciosoPercentual = 0.0f;
	int ticksOciosos = 0;

	//Validacao dos limites de tempo
	if (!m_historico.empty() && m_tickAtual >= 0 && m_tickAtual < static_cast<int>(m_historico.size()))
	{
		if (ImGui::BeginMainMenuBar())
		{
			if (ImGui::BeginMenu("Janelas"))
			{
				ImGui::MenuItem("Tabela de Tarefas", NULL, &m_exibirTabela);
				ImGui::MenuItem("Painel de Configuracao", NULL, &m_exibirConfig);
				ImGui::MenuItem("Painel de Controle", NULL, &m_exibirControles);
				ImGui::MenuItem("Console de Logs", NULL, &m_exibirLogs);
				ImGui::EndMenu();
			}

			ImGui::EndMainMenuBar();
		}

		ImGuiViewport* vp = ImGui::GetMainViewport();
		float altBaixo = vp->Size.y * 0.32f;      
		float yBaixo = vp->Pos.y + vp->Size.y - altBaixo;

		float wControles, wConfig, wTabela, wLogs;

		if (!m_exibirLogs)
		{
			//log escondido
			wTabela = vp->Size.x * 0.50f;
			wControles = vp->Size.x * 0.25f;
			wConfig = vp->Size.x * 0.25f;
			wLogs = 0.0f;
		}
		else
		{
			//log visivel
			wControles = vp->Size.x * 0.25f;
			wConfig = vp->Size.x * 0.25f;
			wLogs = vp->Size.x * 0.25f;
			wTabela = vp->Size.x * 0.25f;
		}

		float xAtual = vp->Pos.x;

		ImVec2 posControles(xAtual, yBaixo);
		ImVec2 tamControles(wControles, altBaixo);
		xAtual += wControles;

		ImVec2 posConfig(xAtual, yBaixo);
		ImVec2 tamConfig(wConfig, altBaixo);
		xAtual += wConfig;

		ImVec2 posTabela(xAtual, yBaixo);
		ImVec2 tamTabela(wTabela, altBaixo);
		xAtual += wTabela;

		ImVec2 posLogs(xAtual, yBaixo);
		ImVec2 tamLogs(wLogs, altBaixo);

		bool configAlteradaNoPainel = false;

		// EXIBICAO DOS PAINEIS ----------------------------------------

		if (m_exibirConfig)
			configAlteradaNoPainel = m_painelConfig.renderizar(posConfig, tamConfig);

		if (m_exibirControles)
			m_painelControles.renderizar(posControles, tamControles);

		if (m_exibirTabela)
		{
			std::vector<TarefaGUI> backupTarefas = m_tarefas;

			if (m_painelTabela.renderizar(posTabela, tamTabela))
			{
				try
				{
					if (m_tickAtual == 0)
					{
						atualizarTarefasNaEngine();
						recalcularSimulacao();
					}
					else
					{
						reescalonarAPartirDoTickAtual();
					}
				}
				catch (const std::exception&)
				{
					m_tarefas = backupTarefas;
				}
			}
		}

		if (m_exibirGantt)
			m_painelGantt.renderizar();

		if (m_exibirLogs)
			desenharJanelaLogs(posLogs, tamLogs);

		// ------------------------------------------------------------------------

		// Checa se houve mudanca estrutural no arquivo
		bool mudancaNoArquivo = (configAlteradaNoPainel && (caminhoArquivo != caminhoArquivoAnterior));

		// Detecta se o algoritmo de escalonamento mudou no Painel de Configuracao
		bool mudancaAlgoritmo = (m_algoritmo != m_algoritmoAnteriorString);

		// Checa se algum atributo estrutural mudou (exige resetar a simulacao para o tick 0)
		bool mudancaDeParametrosGlobais = (m_quantidadeCPUs != m_quantidadeCPUsAnterior ||
			m_quantum != m_quantumAnterior ||
			m_modoExecucao != m_modoExecucaoAnterior ||
			fonteDados != m_fonteDadosAnterior);

		if (mudancaNoArquivo)
		{
			// Faz a troca dos caminhos: o novo vira antigo tambem
			caminhoArquivoAnterior = caminhoArquivo;
			// Carrega o arquivo, reseta o motor e zera m_tickAtual
			carregarArquivoEncontrado();
		}
		else if (mudancaDeParametrosGlobais)	// Mudanca estrutural (ex: numero de CPUs) exige resetar para o tick 0
		{
			// Notifica o usuario via Log AVISO sobre qual alteracao causou o reset da simulacao
			if (m_quantidadeCPUs != m_quantidadeCPUsAnterior)
			{
				registrarLog(TipoLog::AVISO, "Quantidade de CPUs alterada de " + std::to_string(m_quantidadeCPUsAnterior) + " para " + std::to_string(m_quantidadeCPUs) + ". A simulacao foi resetada para o tick 0.");
			}
			if (m_quantum != m_quantumAnterior)
			{
				registrarLog(TipoLog::AVISO, "Valor do Quantum alterado de " + std::to_string(m_quantumAnterior) + " para " + std::to_string(m_quantum) + ". A simulacao foi resetada para o tick 0.");
			}
			if (m_modoExecucao != m_modoExecucaoAnterior)
			{
				registrarLog(TipoLog::AVISO, "Modo de execucao alterado. A simulacao foi resetada para o tick 0.");
			}
			if (fonteDados != m_fonteDadosAnterior)
			{
				// if fonte de dados = mock "dados simulados mock" else motor real engine
				std::string nomeFonte = (fonteDados == ModoFonteDados::MOCK) ? "Dados Simulados (Mock)" : "Motor Real (Engine)";
				registrarLog(TipoLog::AVISO, "Fonte de dados alterada para " + nomeFonte + ". A simulacao foi resetada para o tick 0.");
			}

			// Se houve mudanca de parametros globais deve reiniciar a simulacao
			recalcularSimulacao();


			// Zera os ticks
			m_tickAtual = 0;

			//Atualiza as variaveis que afetam todas as tarefas
			m_quantidadeCPUsAnterior = m_quantidadeCPUs;
			m_quantumAnterior = m_quantum;
			m_algoritmoAnteriorString = m_algoritmo; // Atualiza a string do algoritmo
			m_modoExecucaoAnterior = m_modoExecucao;
			m_fonteDadosAnterior = fonteDados;
		}
		else if (mudancaAlgoritmo) // Alteracao dinamica de algoritmo no meio do processo
		{
			m_algoritmoAnteriorString = m_algoritmo; 

			if (m_tickAtual == 0)
			{
				// Se a simulacao estiver no inicio, recalcula do zero
				recalcularSimulacao();
			}
			else
			{
				// Se estiver no meio da simulacao (tick > 0), preserva o historico passado 
				// e reescalona o futuro a partir do tick atual com o novo algoritmo escolhido
				GerenciadorGUI::registrarLog(TipoLog::INFO, "Algoritmo alterado para " + m_algoritmo + " no tick " + std::to_string(m_tickAtual) + ". Reescalonando o futuro.");
				reescalonarAPartirDoTickAtual();
			}
		}

		// Exportacao de imagem SVG
		if (m_solicitarExportacao)
		{
			screenShotAvancada();
		}

		// Funcionamento do botao reset
		if (resetSolicitado)
		{
			recalcularSimulacao();
			resetSolicitado = false;
		}

		// Preparacao para o calculo e insercao das metricas do escalonamento
		if (m_exibirConfig)
		{
			if (fonteDados == ModoFonteDados::ENGINE_REAL && m_motor != nullptr)
			{
				// Utilizacao da cpu
				utilizacao = m_motor->calculaUtilizacaoCPU();

				// Teste de escalonabilidade
				escalonavel = m_motor->verificaEscalabilidade();

				const auto& historico = m_motor->getHistorico();
				int totalTicks = static_cast<int>(historico.size());
				int totalSlotsCPU = 0;

				// Se tem zero ticks nao faz
				if (totalTicks > 0)
				{
					for (size_t i = 0; i < historico.size(); i++)
					{
						// Acumula prazos perdidos do tick
						totalDeadlines += static_cast<int>(historico[i].idDeadlinesPerdidas.size());

						// Conta slots ociosos e total de slots de CPU no tick
						for (size_t exe = 0; exe < historico[i].tarefasExecutadas.size(); exe++)
						{
							totalSlotsCPU++;
							if (historico[i].tarefasExecutadas[exe].getId() == "-1")
							{
								ticksOciosos++;
							}
						}
					}

					//  Calcula a porcentagem de ociosidade EM RELACAO AO PODER TOTAL DE TODAS AS CPUS
					if (totalSlotsCPU > 0)
					{
						tempoOciosoPercentual = (((float)(ticksOciosos)) / ((float)(totalSlotsCPU))) * 100.0f;
					}

					// Se tudo deu certo pode renderizar
					m_painelConfig.renderizarMetricas(m_tarefas, utilizacao, escalonavel, totalDeadlines, tempoOciosoPercentual);
				}
			}
		}
	}
}

// Carrega o arquivo colocado pelo usuario no PainelConfiguracao
// Carrega o arquivo colocado pelo usuario no PainelConfiguracao
void GerenciadorGUI::carregarArquivoEncontrado()
{
	std::vector<TarefaGUI> backupTarefasGUI = m_tarefas;
	std::vector<Tarefa> backupTarefasMotor = (m_motor != nullptr) ? m_motor->getTarefas() : std::vector<Tarefa>{};
	int backupCPUs = m_quantidadeCPUs;
	int backupQuantum = m_quantum;
	std::string backupAlgoritmo = m_algoritmo;
	std::string backupAlgoritmoStr = m_algoritmoAnteriorString;
	int backupAlgoritmoSel = m_algoritmoSelecionado;
	int backupTickAtual = m_tickAtual;
	ModoFonteDados backupFonte = fonteDados;

	// Try catch pra impedir que um erro de leitura estrague tudo
	try
	{
		// Instanciacao local do leitor
		Leitor leitor;
		Configuracao config = leitor.lerArquivo(caminhoArquivo);

		if (caminhoArquivoAnterior != "")
			registrarLog(TipoLog::AVISO, "Novo arquivo carregado ('" + caminhoArquivo + "'). A simulacao foi resetada para o tick 0.");

		// Garante que o modo de fonte de dados eh a ENGINE REAL mesmo
		fonteDados = ModoFonteDados::ENGINE_REAL;
		m_fonteDadosAnterior = ModoFonteDados::ENGINE_REAL;

		// Atualizacao do estado na GUI
		m_quantidadeCPUs = config.quantidadeCPUs;
		m_quantidadeCPUsAnterior = m_quantidadeCPUs;

		m_quantum = config.quantum;
		m_quantumAnterior = m_quantum;

		TipoAlgoritmo tipodesse = config.algoritmo;

		// Selecao do algoritmo
		if (tipodesse == TipoAlgoritmo::RATE_MONOTONIC)
		{
			m_algoritmo = "RM";
			m_algoritmoSelecionado = 0;
		}
		else if (tipodesse == TipoAlgoritmo::EARLIEST_DEADLINE_FIRST)
		{
			m_algoritmo = "EDF";
			m_algoritmoSelecionado = 1;
		}
		else
		{
			m_algoritmo = "Outro";
			m_algoritmoSelecionado = 2;
		}
		m_algoritmoAnterior = m_algoritmoSelecionado;
		m_algoritmoAnteriorString = m_algoritmo;

		// Limpa os vetores de tarefas da interface grafica e do motor interno 
		m_tarefas.clear();
		m_motor->limparTarefas();

		// Paleta de cores de precaucao
		const std::vector<std::string> paletaCores = { "#FF5733", "#33FF57", "#3357FF", "#F39C12", "#8E44AD", "#1ABC9C", "#D35400", "#2C3E50" };

		// Converte as tarefas lidas do arquivo para tarefas de GUI e coloca elas no vetor de tarefas
		for (size_t i = 0; i < config.tarefas.size(); i++)
		{
			Tarefa& t = config.tarefas[i];

			TarefaGUI tGUI;
			tGUI.id = t.getId();
			tGUI.duracao = t.getDuracao();
			tGUI.periodo = t.getPeriodo();
			tGUI.prazo = t.getPrazo();
			tGUI.ingresso = t.getIngresso();
			tGUI.prioridade = t.getPrioridade();

			// Novas informacoes pertinentes ao projeto B
			tGUI.periodicidade = t.getPeriodicidade();
			tGUI.tipoServidor = t.getTipoServidor();
			tGUI.tarefaServidor = t.ehServidor();
			tGUI.stringInstantes = t.getInstantesEsporadicosString();

			std::string corValida = t.getCor();

			// Se a cor do arquivo for invalida coloca uma qualquer da paleta
			if (corValida.empty() || corValida == "\0" || corValida == "null")
			{
				corValida = paletaCores[i % paletaCores.size()];
			}
			strncpy(tGUI.cor, corValida.c_str(), sizeof(tGUI.cor) - 1);
			tGUI.cor[sizeof(tGUI.cor) - 1] = '\0';

			m_tarefas.push_back(tGUI);
		}

		// Prepara os parametros no motor
		m_tickAtual = 0;
		m_motor->setAlgoritmo(config.algoritmo);
		m_motor->setQuantidadeCPUs(m_quantidadeCPUs);
		m_motor->setQuantum(m_quantum);

		// Valida atributos individuais das tarefas (corrigindo sem abortar) antes do teste de escalonabilidade
		for (size_t i = 0; i < m_tarefas.size(); i++)
		{
			validarTarefa(m_tarefas[i], "Arquivo");
		}

		// Reconstroi o vetor de tarefas candidatas ja corrigidas para o teste de escalonabilidade
		std::vector<Tarefa> tarefasCandidatas;
		for (size_t i = 0; i < m_tarefas.size(); i++)
		{
			const TarefaGUI& tGUI = m_tarefas[i];
			if (tGUI.periodo >= 0)
			{
				Tarefa tCand(tGUI.id, tGUI.duracao, tGUI.periodo, tGUI.prazo, tGUI.ingresso, tGUI.prioridade, tGUI.cor);
				tCand.setEstado(tGUI.estado);
				tarefasCandidatas.push_back(tCand);
			}
			else
			{
				std::vector<int> instantesEsp = leitor.criarVetorInstantes(tGUI.stringInstantes, tGUI.id);
				Tarefa tCand(tGUI.id, tGUI.duracao, tGUI.periodo, tGUI.prazo, tGUI.ingresso, tGUI.prioridade, tGUI.cor, instantesEsp);
				tCand.setEstado(tGUI.estado);
				tarefasCandidatas.push_back(tCand);
			}
		}

		// Requisito 3: descarta o conjunto caso nao seja escalonavel
		if (!m_motor->verificaEscalabilidade(tarefasCandidatas))
		{
			notificarEErro("O conjunto de tarefas do arquivo '" + caminhoArquivo + "' nao eh escalonavel (ou falta servidor para tarefas aperiodicas/esporadicas). Conjunto descartado.");
		}
		else
		{
			atualizarTarefasNaEngine();

			m_motor->resetSimulacao();
			m_motor->executaTempoReal();

			sincronizarComEngine();

			registrarLog(TipoLog::INFO, "Arquivo '" + caminhoArquivo + "' carregado com sucesso (" + std::to_string(m_tarefas.size()) + " tarefas).");
		}
	}
	catch (const std::exception& e)
	{
		// Restaura o estado anterior para nao apagar a tela caso o arquivo seja invalido ou nao escalonavel
		m_tarefas = backupTarefasGUI;
		m_tickAtual = backupTickAtual;
		fonteDados = backupFonte;
		m_fonteDadosAnterior = backupFonte;
		m_quantidadeCPUs = backupCPUs;
		m_quantidadeCPUsAnterior = backupCPUs;
		m_quantum = backupQuantum;
		m_quantumAnterior = backupQuantum;
		m_algoritmo = backupAlgoritmo;
		m_algoritmoAnteriorString = backupAlgoritmoStr;
		m_algoritmoSelecionado = backupAlgoritmoSel;
		m_algoritmoAnterior = backupAlgoritmoSel;

		if (m_motor != nullptr)
		{
			m_motor->limparTarefas();
			for (const auto& t : backupTarefasMotor)
			{
				m_motor->addTarefa(t);
			}
			if (m_algoritmo == "RM")
				m_motor->setAlgoritmo(TipoAlgoritmo::RATE_MONOTONIC);
			else if (m_algoritmo == "EDF")
				m_motor->setAlgoritmo(TipoAlgoritmo::EARLIEST_DEADLINE_FIRST);
			m_motor->setQuantidadeCPUs(m_quantidadeCPUs);
			m_motor->setQuantum(m_quantum);
		}

		registrarLog(TipoLog::ERRO, "Falha ao carregar arquivo '" + caminhoArquivo + "': " + std::string(e.what()));
	}
}

void GerenciadorGUI::recalcularSimulacao()
{
	if (fonteDados == ModoFonteDados::ENGINE_REAL && m_motor != nullptr)
	{
		// Configura o algoritmo
		if (m_algoritmo == "RM")
			m_motor->setAlgoritmo(TipoAlgoritmo::RATE_MONOTONIC);
		else if (m_algoritmo == "EDF")
			m_motor->setAlgoritmo(TipoAlgoritmo::EARLIEST_DEADLINE_FIRST);

		m_motor->setQuantidadeCPUs(m_quantidadeCPUs);
		m_motor->setQuantum(m_quantum);

		m_motor->resetSimulacao();

		// Executa a simulacao completa para gerar todo o histohrico do hiperper�odo/t�rmino
		m_motor->executaTempoReal();

		sincronizarComEngine();
	}
	else if (fonteDados == ModoFonteDados::MOCK)
	{
		m_tarefas = GeradorMock::criarTarefasIniciais();
		m_historico = GeradorMock::gerarHistoricoInicial(m_tarefas, 50, m_quantidadeCPUs, m_quantum);
	}

	m_totalTicks = static_cast<int>(m_historico.size());
}

void GerenciadorGUI::sincronizarComEngine()
{
	// Limpa os vetores
	m_historico.clear();
	m_tarefas.clear();

	if (m_motor == nullptr) 
		return;

	// Para guardar o maior ID
	std::string maiorID = "0";

	// Conversao das tarefas da Engine para TarefaGUI
	for (size_t t = 0; t < m_motor->getTarefas().size(); t++)
	{
		Tarefa tReal = m_motor->getTarefas()[t];
		TarefaGUI tGUI;

		std::string idAtual = tReal.getId();

		//confere se tem algum id igual
		for (const auto& jaAdicionada : m_tarefas)
		{
			if (jaAdicionada.id == idAtual)
			{
				registrarLog(TipoLog::ERRO, "Funcao sincronizarComEngine - Tarefa " + jaAdicionada.id + ": ID repetido. Ajustado para " + maiorID + "1" );
				idAtual = maiorID + "1";
				break;
			}
		}

		tGUI.id = idAtual;

		std::string corAtual = tReal.getCor();

		//impede duas tarefas de terem a mesma cor
		bool corRepetida = true;
		while (corRepetida)
		{
			corRepetida = false;
			for (const auto& jaAdicionada : m_tarefas)
			{
				if (std::string(jaAdicionada.cor) == corAtual)
				{
					corRepetida = true;
					break;
				}
			}

			if (corRepetida)
			{
				tReal.resetaCor();
				corAtual = tReal.getCor();
			}
		}

		tGUI.duracao = tReal.getDuracao();
		tGUI.periodo = tReal.getPeriodo();
		tGUI.prazo = tReal.getPrazo();
		tGUI.ingresso = tReal.getIngresso();

		// Novas informacoes do projeto B

		tGUI.periodicidade = tReal.getPeriodicidade();
		tGUI.tipoServidor = tReal.getTipoServidor();
		tGUI.tarefaServidor = tReal.ehServidor();
		tGUI.stringInstantes = tReal.getInstantesEsporadicosString();

		strncpy(tGUI.cor, tReal.getCor().c_str(), sizeof(tGUI.cor) - 1);
		tGUI.cor[sizeof(tGUI.cor) - 1] = '\0';

		//Falta pegar os eventos mas isso eh pra parte 2 !!!

		tGUI.prioridade = tReal.getPrioridade();

		m_tarefas.push_back(tGUI);
	}

	//ordena as tarefas do menor para o maior id com funcao lambda
	std::sort(m_tarefas.begin(), m_tarefas.end(), [](const TarefaGUI& a, const TarefaGUI& b) {
		return a.id > b.id;
		});

	// Conversao do historico de ticks do motor para SnapshotTick
	const auto& historicoEngine = m_motor->getHistorico();

	for (size_t i = 0; i < historicoEngine.size(); i++)
	{
		// Pega um passo do historico todo pra analisar, analisa um passo de cada vez
		const Historico& historicoPasso = historicoEngine[i];
		SnapshotTick snapGUI;

		// SINCRONIZA A INTERFACE GRAFICA COM A ENGINE OH MY GOD
		snapGUI.tick = historicoPasso.tempo;

		// Verifica cada cpu que estava sendo usada no instante em analise
		for (size_t cpuj = 0; cpuj < historicoPasso.tarefasExecutadas.size(); cpuj++)
		{
			EstadoCPU estadocpu;
			estadocpu.idCpu = static_cast<int>(cpuj + 1); // Atribui um id pro cpu, que comeca no cpu 1, cpu 2, etc
			estadocpu.idTarefaExecutando = historicoPasso.tarefasExecutadas[cpuj].getId();	// Pega o id da tarefa que estava sendo executada
			snapGUI.cpus.push_back(estadocpu);	// Coloca esse cpu na lista desse insante, com o id dele e da tarefa
		}

		// Aqui tem a parte que adquirimos as informacoes da TCB das tarefas
		for (size_t s = 0; s < historicoPasso.tarefas.size(); s++)
		{
			Tarefa tMotor = historicoPasso.tarefas[s];

			SnapshotTarefaGUI t;
			t.idTarefa = tMotor.getId();

			// Duracao restante eh igual na GUI e no Motor
			t.duracaoRestante = tMotor.getTempoRestante();

			// Prazo restante eh a proxima deadline/prazo tirando o tempo atual
			// Se for negativo, por seguranca, escolhe o zero
			t.prazoRestante = std::max(0, tMotor.getProximoDeadline() - historicoPasso.tempo);

			// Procura se a tarefa esta na lista de tarefas que estao executando
			// Se sim confirma no booleano
			bool executandoSim = false;
			for (size_t e = 0; e < snapGUI.cpus.size(); e++)
			{
				// Verifica se para a tarefa t em analise, ela esta sendo executada por algum cpu
				EstadoCPU& cpuEmAnalise = snapGUI.cpus[e];
				if (cpuEmAnalise.idTarefaExecutando == t.idTarefa)
				{
					// Caso o id aramazenado no cpu seja o mesmo que o ID da tarefa,
					// Ela esta sendo executada
					executandoSim = true;
					break;
				}
			}

			if (executandoSim || tMotor.getEstado() == EstadoTarefa::EXECUTANDO)	// Se esta na lista de tarefas executando.... obviamente esta executando
			{
				t.estado = EstadoTarefa::EXECUTANDO;
			}
			else if (tMotor.getEstado() == EstadoTarefa::TERMINADA || tMotor.getQuantidadeExecucoes() >= 10)
				// Por garantia colocamos duas condicoes pra encontra a tarefa terminada
			{
				t.estado = EstadoTarefa::TERMINADA;
			}
			else if (tMotor.getProximaLiberacao() <= historicoPasso.tempo && tMotor.getTempoRestante() > 0 && tMotor.getEstado() != EstadoTarefa::SUSPENSA)
			{
				// A tarefa so entra na Fila de Prontas quando seu periodo chegou (Mensagem do discord do professor esclareceu)
				// (proximaLiberacao <= tempo) e ela possui duracao restante a ser executada na instancia.
				t.estado = EstadoTarefa::PRONTA;
			}
			else
			{
				// Se a tarefa encerrou sua execucao da instancia e aguarda a chegada do proximo periodo
				// (ou se foi suspensa manualmente pelo usuario), dai ela fica suspensa
				t.estado = EstadoTarefa::SUSPENSA;
			}

			snapGUI.tarefas.push_back(t);

			// Atualiza o total de ticks
			m_totalTicks = static_cast<int>(m_historico.size());
		}

		// Pega os eventos do motor para poder ilustrar
		snapGUI.eventos = historicoPasso.eventos;

		//Adicao do Snapshot de Tick modificado no historico GUI
		m_historico.push_back(snapGUI);
	}
}

// Nessa funcao tiramos uma foto da nossa execucao de forma muito tecnologica pra conseguir aguentar 50 tarefas
void GerenciadorGUI::screenShotAvancada()
{
	if (m_historico.empty() || m_tarefas.empty())
		return;

	// Pega as informacoes da execucao
	int totalTicks = static_cast<int>(m_historico.size());
	int numTarefas = static_cast<int>(m_tarefas.size());
	int totalCpus = (m_quantidadeCPUs != 0) ? m_quantidadeCPUs : 1;

	// Dimensoes do grafico vetorial
	float larguraTick = 70.0f;
	float alturaLinha = 40.0f;
	float margemEsq = 90.0f;
	float margemTopo = 50.0f + (totalCpus * 25.0f);

	float larguraTotal = margemEsq + (totalTicks * larguraTick) + 50.0f;
	float alturaTotal = margemTopo + (numTarefas * alturaLinha) + 50.0f;

	std::string prefixo = "resultado_simulacao_gantt";
	std::string extensao = ".svg";
	std::string caminhoFinal = prefixo + extensao;

	int contador = 1;
	while (FileExists(caminhoFinal.c_str()))
	{
		caminhoFinal = prefixo + "_" + std::to_string(contador) + extensao;
		contador++;
	}

	std::ofstream svg(caminhoFinal);
	if (!svg.is_open())
	{
		m_solicitarExportacao = false;
		return;
	}

	svg << "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"no\"?>\n";
	svg << "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"" << larguraTotal
		<< "\" height=\"" << alturaTotal << "\" viewBox=\"0 0 " << larguraTotal << " " << alturaTotal << "\">\n";

	// Bloco <defs> para criar padrões de hachura dinâmicos baseados nas cores de cada tarefa
	svg << "<defs>\n";
	for (size_t i = 0; i < m_tarefas.size(); i++)
	{
		std::string corHex = m_tarefas[i].cor;
		if (corHex.empty() || corHex[0] != '#') corHex = "#6495ED";

		// Limpa o # para usar como ID seguro no SVG
		// Pega a substring sem a #
		std::string idCor = corHex.substr(1);

		// Cria um padrão SVG hachurado único para cada cor de tarefa
		svg << "<pattern id=\"hachura_" << idCor << "\" width=\"10\" height=\"10\" patternUnits=\"userSpaceOnUse\" patternTransform=\"rotate(45)\">\n";
		svg << "<rect width=\"10\" height=\"10\" fill=\"#000000\"/>\n"; // Fundo preto do estado suspenso
		svg << "<line x1=\"0\" y1=\"0\" x2=\"0\" y2=\"10\" stroke=\"" << corHex << "\" stroke-width=\"3\"/>\n";
		svg << "</pattern>\n";
		// Padrao pontilhado preto para servidores em execucao
		svg << "<pattern id=\"servidor_" << idCor << "\" width=\"10\" height=\"10\" patternUnits=\"userSpaceOnUse\">\n";
		svg << "<rect width=\"10\" height=\"10\" fill=\"" << corHex << "\"/>\n";
		svg << "<circle cx=\"5\" cy=\"5\" r=\"1.8\" fill=\"#000000\" fill-opacity=\"0.82\"/>\n";
		svg << "</pattern>\n";
	}
	svg << "</defs>\n";

	svg << "<rect width=\"100%\" height=\"100%\" fill=\"#1E1E1E\"/>\n";

	std::vector<TarefaGUI> t_Ord = m_tarefas;
	std::sort(t_Ord.begin(), t_Ord.end(), [](const TarefaGUI& a, const TarefaGUI& b) {
		return a.id > b.id;
		});

	size_t limiteTicks = (m_modoExecucao == 0) ? std::min(static_cast<size_t>(m_tickAtual + 1), m_historico.size()) : m_historico.size();

	// Linhas e Rótulos das CPUs no Topo
	for (int c = 0; c < totalCpus; c++)
	{
		int idCpu = c + 1;
		float yCentro = margemTopo - 30.0f - (c * 22.0f);

		svg << "<text x=\"15\" y=\"" << (yCentro + 5.0f)
			<< "\" fill=\"#B4EEB4\" font-family=\"sans-serif\" font-size=\"13\" font-weight=\"bold\">CPU " << idCpu << "</text>\n";
	}

	// Régua de Ticks e Linhas Verticais de Grade
	for (int t = 0; t < totalTicks; t++)
	{
		float x = margemEsq + (t * larguraTick);
		float yTop = margemTopo;
		float yBottom = margemTopo + (t_Ord.size() * alturaLinha);

		svg << "<text x=\"" << (x + 5.0f) << "\" y=\"" << (margemTopo - 15.0f)
			<< "\" fill=\"#A0A0A0\" font-family=\"sans-serif\" font-size=\"14\">" << t << "</text>\n";

		svg << "<line x1=\"" << x << "\" y1=\"" << yTop << "\" x2=\"" << x << "\" y2=\"" << yBottom
			<< "\" stroke=\"#404040\" stroke-width=\"1\"/>\n";
	}

	// Rótulos das Tarefas no Eixo Y e Linhas Horizontais
	for (size_t i = 0; i < t_Ord.size(); i++)
	{
		float y = margemTopo + (i * alturaLinha);
		float xMin = margemEsq;
		float xMax = margemEsq + (totalTicks * larguraTick);

		svg << "<text x=\"10\" y=\"" << (y + 25.0f)
			<< "\" fill=\"#FFFFFF\" font-family=\"sans-serif\" font-size=\"14\" font-weight=\"bold\">Tarefa "
			<< t_Ord[i].id << "</text>\n";

		svg << "<line x1=\"" << xMin << "\" y1=\"" << (y + alturaLinha) << "\" x2=\"" << xMax << "\" y2=\"" << (y + alturaLinha)
			<< "\" stroke=\"#404040\" stroke-width=\"1\"/>\n";
	}

	// Blocos de Execução, Estados e Eventos
	for (int t = 0; t < static_cast<int>(limiteTicks); t++)
	{
		const SnapshotTick& snap = m_historico[t];

		for (size_t c = 0; c < snap.cpus.size(); c++)
		{
			int idCpu = snap.cpus[c].idCpu;
			bool executandoAgora = (snap.cpus[c].idTarefaExecutando != "-1");
			bool executandoAntes = false;

			if (t > 0)
			{
				const SnapshotTick& snapAnterior = m_historico[t - 1];
				for (const auto& cpuAnt : snapAnterior.cpus)
				{
					if (cpuAnt.idCpu == idCpu)
					{
						executandoAntes = (cpuAnt.idTarefaExecutando != "-1");
						break;
					}
				}
			}

			bool ligou = (!executandoAntes && executandoAgora);
			bool desligou = (executandoAntes && !executandoAgora);

			if (ligou || desligou)
			{
				float xCell = margemEsq + (t * larguraTick);
				float xCentro = ligou ? (xCell + 14.0f) : (xCell + larguraTick - 14.0f);
				int idxCpu = idCpu - 1;
				float yCentro = margemTopo - 30.0f - (idxCpu * 22.0f);
				std::string corCirculo = ligou ? "#00B400" : "#DC0000";

				svg << "<circle cx=\"" << xCentro << "\" cy=\"" << yCentro << "\" r=\"9\" fill=\"" << corCirculo << "\" stroke=\"#000000\" stroke-width=\"1.5\"/>\n";
				svg << "<text x=\"" << (xCentro - 4.0f) << "\" y=\"" << (yCentro + 4.0f)
					<< "\" fill=\"#FFFFFF\" font-family=\"sans-serif\" font-size=\"11\" font-weight=\"bold\">" << idCpu << "</text>\n";
			}
		}

		for (size_t i = 0; i < t_Ord.size(); i++)
		{
			float x = margemEsq + (t * larguraTick);
			float y = margemTopo + (i * alturaLinha);

			const SnapshotTarefaGUI* snapCerto = nullptr;
			for (size_t j = 0; j < snap.tarefas.size(); j++)
			{
				if (snap.tarefas[j].idTarefa == t_Ord[i].id)
				{
					snapCerto = &snap.tarefas[j];
					break;
				}
			}

			if (!snapCerto) continue;

			std::string corHex = t_Ord[i].cor;
			if (corHex.empty() || corHex[0] != '#') corHex = "#6495ED";
			std::string idCor = corHex.substr(1);

			if (snapCerto->estado == EstadoTarefa::EXECUTANDO)
			{
				if (t_Ord[i].tarefaServidor)
				{
					// Retangulo com padrao pontilhado preto e borda dupla espessa preta
					svg << "<rect x=\"" << x << "\" y=\"" << y << "\" width=\"" << larguraTick << "\" height=\"" << alturaLinha
						<< "\" fill=\"url(#servidor_" << idCor << ")\" stroke=\"#000000\" stroke-width=\"3\"/>\n";
					svg << "<rect x=\"" << (x + 4.0f) << "\" y=\"" << (y + 4.0f) << "\" width=\"" << (larguraTick - 8.0f) << "\" height=\"" << (alturaLinha - 8.0f)
						<< "\" fill=\"none\" stroke=\"#000000\" stroke-width=\"1.5\"/>\n";
				}
				else
				{
					svg << "<rect x=\"" << x << "\" y=\"" << y << "\" width=\"" << larguraTick << "\" height=\"" << alturaLinha
						<< "\" fill=\"" << corHex << "\" stroke=\"#000000\" stroke-width=\"1\"/>\n";
				}

				const char* letraTipo = nullptr;
				if (t_Ord[i].tarefaServidor)
					letraTipo = "S";
				else if (t_Ord[i].periodicidade == TipoTarefa::APERIODICA || t_Ord[i].periodo == 0)
					letraTipo = "A";
				else if (t_Ord[i].periodicidade == TipoTarefa::ESPORADICA || t_Ord[i].periodo < 0)
					letraTipo = "E";

				if (letraTipo != nullptr)
				{
					float cx = x + (larguraTick * 0.5f);
					float cy = y + (alturaLinha * 0.5f) + 5.0f;
					svg << "<text x=\"" << cx << "\" y=\"" << cy
						<< "\" text-anchor=\"middle\" fill=\"#FFFFFF\" stroke=\"#000000\" stroke-width=\"0.7\" paint-order=\"stroke\" font-family=\"sans-serif\" font-size=\"16\" font-weight=\"bold\">"
						<< letraTipo << "</text>\n";
				}
			}
			else if (snapCerto->estado == EstadoTarefa::PRONTA)
			{
				svg << "<rect x=\"" << x << "\" y=\"" << y << "\" width=\"" << larguraTick << "\" height=\"" << alturaLinha 
					<< "\" fill=\"none\" stroke=\"#808080\" stroke-width=\"1\"/>\n";
			}
			else if (snapCerto->estado == EstadoTarefa::SUSPENSA)
			{
				// Preenche com o padrão hachurado diagonal utilizando a cor da tarefa e fundo preto
				svg << "<rect x=\"" << x << "\" y=\"" << y << "\" width=\"" << larguraTick << "\" height=\"" << alturaLinha 
					<< "\" fill=\"url(#hachura_" << idCor << ")\" stroke=\"#808080\" stroke-width=\"1\"/>\n";
			}
			else if (snapCerto->estado == EstadoTarefa::TERMINADA)
			{
				// Fundo cinza-escuro sólido
				svg << "<rect x=\"" << x << "\" y=\"" << y << "\" width=\"" << larguraTick << "\" height=\"" << alturaLinha 
					<< "\" fill=\"#2D2D2D\" stroke=\"#464646\" stroke-width=\"1\"/>\n";

				// Traço diagonal preto cruzando o bloco de ponta a ponta
				svg << "<line x1=\"" << x << "\" y1=\"" << (y + alturaLinha) << "\" x2=\"" << (x + larguraTick) << "\" y2=\"" << y 
					<< "\" stroke=\"#000000\" stroke-width=\"1.5\"/>\n";
			}
		}

		// Eventos Especiais (Ingresso, Conclusão, Deadline, Desempate)
		for (size_t e = 0; e < snap.eventos.size(); e++)
		{
			const EventoGantt& ev = snap.eventos[e];

			int linhaIndex = -1;
			for (size_t i = 0; i < t_Ord.size(); i++)
			{
				if (t_Ord[i].id == ev.idTarefa)
				{
					linhaIndex = static_cast<int>(i);
					break;
				}
			}

			if (linhaIndex == -1) continue;

			float x = margemEsq + (t * larguraTick);
			float y = margemTopo + (linhaIndex * alturaLinha);

			if (ev.tipo == TipoEvento::INGRESSO)
			{
				float xEsq = x;
				float yTopo = y + 12.0f;
				float yBase = y;
				svg << "<polygon points=\"" << xEsq << "," << yTopo << " " << (xEsq - 8.0f) << "," << yBase << " " << (xEsq + 8.0f) << "," << yBase << "\" fill=\"#00FF00\"/>\n";
			}
			else if (ev.tipo == TipoEvento::DEADLINE_STOURO)
			{
				float raioX = 10.0f;
				float yCentro = y + (alturaLinha * 0.5f);
				svg << "<line x1=\"" << (x - raioX) << "\" y1=\"" << (yCentro - raioX) << "\" x2=\"" << (x + raioX) << "\" y2=\"" << (yCentro + raioX) << "\" stroke=\"#FF0000\" stroke-width=\"2.5\"/>\n";
				svg << "<line x1=\"" << (x + raioX) << "\" y1=\"" << (yCentro - raioX) << "\" x2=\"" << (x - raioX) << "\" y2=\"" << (yCentro + raioX) << "\" stroke=\"#FF0000\" stroke-width=\"2.5\"/>\n";
			}
			else if (ev.tipo == TipoEvento::SORTEIO_DESEMPATE)
			{
				float cx = x + (larguraTick / 2.0f);
				float cy = y + (alturaLinha / 2.0f);
				svg << "<circle cx=\"" << cx << "\" cy=\"" << cy << "\" r=\"4\" fill=\"#FFD700\"/>\n";
			}
			else if (ev.tipo == TipoEvento::CONCLUSAO)
			{
				float xDir = x + larguraTick;
				float yTopo = y - 12.0f;
				float yBase = y;
				svg << "<polygon points=\"" << xDir << "," << yTopo << " " << (xDir - 8.0f) << "," << yBase << " " << (xDir + 8.0f) << "," << yBase << "\" fill=\"#0000FF\"/>\n";
			}
		}
	}

	svg << "</svg>\n";
	svg.close();

	registrarLog(TipoLog::INFO, "Imagem " + prefixo + "_" + std::to_string(contador-1) + extensao + " criada com sucesso.");

	m_solicitarExportacao = false;
}

// Se houve mudanca nas tarefas pela GUI ele vai atualizar as tarefas na ENGINE
void GerenciadorGUI::atualizarTarefasNaEngine()
{
	if (m_motor == nullptr)
	{
		return;
	}

	// Garante que nao tem erros semanticos em todas as tarefas vindas da GUI ou do arquivo de uma so vez
	for (size_t i = 0; i < m_tarefas.size(); i++)
	{
		validarTarefa(m_tarefas[i], "Simulacao");
	}

	std::vector<Tarefa> candidatas;


	// Monta o conjunto de tarefas candidatas antes de alterar as tarefas do motor
	if (m_tickAtual == 0) // SE NAO TIVER COMECADO A SIMULACAO, REINICIA TUDO
	{
		for (size_t i = 0; i < m_tarefas.size(); i++)
		{
			const TarefaGUI& tGUI = m_tarefas[i];
			std::string corStringue = tGUI.cor;
			
			if (tGUI.periodo >= 0)
			{
				Tarefa tReal(tGUI.id,
					tGUI.duracao,
					tGUI.periodo,
					tGUI.prazo,
					tGUI.ingresso,
					tGUI.prioridade,
					corStringue);

				tReal.setEstado(tGUI.estado);
				candidatas.push_back(tReal);
			}
			else
			{
				Leitor leitor;
				std::vector<int> instantesEsporadicos = leitor.criarVetorInstantes(tGUI.stringInstantes, tGUI.id);
				
				Tarefa tReal(tGUI.id,
					tGUI.duracao,
					tGUI.periodo,
					tGUI.prazo,
					tGUI.ingresso,
					tGUI.prioridade,
					corStringue,
					instantesEsporadicos);

				tReal.setEstado(tGUI.estado);
				candidatas.push_back(tReal);
			}			
		}
	}
	else // SE ESTIVER NO MEIO DA SIMULACAO: Copia o estado atual do motor
	{
		candidatas = m_motor->getTarefas();

		// Atualiza tarefas existentes ou insere novas
		for (size_t i = 0; i < m_tarefas.size(); i++)
		{
			const TarefaGUI& tGUI = m_tarefas[i];
			bool encontrada = false;

			// Procura a tarefa pra saber se eh pra editar apenas
			for (size_t j = 0; j < candidatas.size(); j++)
			{
				if (candidatas[j].getId() == tGUI.id)
				{
					encontrada = true;

					// Atualiza todos os parametros alterados na tabela
					candidatas[j].setIngresso(tGUI.ingresso);
					candidatas[j].setDuracao(tGUI.duracao);
					candidatas[j].setPeriodo(tGUI.periodo);
					candidatas[j].setPrazo(tGUI.prazo);
					candidatas[j].setEstado(tGUI.estado);
					candidatas[j].setCor(tGUI.cor);
					break;
				}
			}

			// Se for uma tarefa nova, adiciona ela na simulacao
			if (!encontrada)
			{
				if (tGUI.periodo >= 0)
				{
					Tarefa tNova(tGUI.id,
						tGUI.duracao,
						tGUI.periodo,
						tGUI.prazo,
						tGUI.ingresso,
						tGUI.prioridade,
						tGUI.cor
					);

					tNova.setEstado(tGUI.estado);
					candidatas.push_back(tNova);
				}
				else
				{
					Leitor leitor;
					std::vector<int> instantesEsporadicos = leitor.criarVetorInstantes(tGUI.stringInstantes, tGUI.id);

					Tarefa tNova(tGUI.id,
						tGUI.duracao,
						tGUI.periodo,
						tGUI.prazo,
						tGUI.ingresso,
						tGUI.prioridade,
						tGUI.cor,
						instantesEsporadicos);

					tNova.setEstado(tGUI.estado);
					candidatas.push_back(tNova);
				}				
			}
		}


		// Remove da copia candidata qualquer tarefa que tenha sido deletada na tabela
		for (auto it = candidatas.begin(); it != candidatas.end(); )
		{
			bool aindaExiste = false;
			for (size_t i = 0; i < m_tarefas.size(); i++)
			{
				if (m_tarefas[i].id == it->getId())
				{
					aindaExiste = true;
					break;
				}
			}

			if (!aindaExiste)
			{
				it = candidatas.erase(it);
			}
			else
			{
				++it;
			}
		}
	}

	// Antes de simplesmente inserir as tarefas novas,
	// elas são armazenadas no vetor candidatas e testadas 
	// se o sistema se mantem escalonavel

	if (!m_motor->verificaEscalabilidade(candidatas))
	{
		notificarEErro("Conjunto de tarefas nao escalonavel para o algoritmo " + m_algoritmo + " (ou ausencia de servidor para tarefas aperiodicas/esporadicas).");
	}
	else
	{
		m_motor->limparTarefas();
		for (size_t j = 0; j < candidatas.size(); j++)
		{
			m_motor->addTarefa(candidatas[j]);
		}
	}
}

// Usado para as alterações pelo usuario que nao resetam a simulacao toda, apenas alteram de um ponto em diante
void GerenciadorGUI::reescalonarAPartirDoTickAtual()
{
	if (m_motor == nullptr || fonteDados != ModoFonteDados::ENGINE_REAL)
		return;

	// Trunca o histohrico da Engine do tick atual em diante
	m_motor->resetaAPartirDe(m_tickAtual);

	atualizarTarefasNaEngine();

	// Garante que o algoritmo correto esteja definido
	if (m_algoritmo == "RM")
		m_motor->setAlgoritmo(TipoAlgoritmo::RATE_MONOTONIC);
	else if (m_algoritmo == "EDF")
		m_motor->setAlgoritmo(TipoAlgoritmo::EARLIEST_DEADLINE_FIRST);

	// Simula o futuro a partir da agulha de tempo atual at� o final
	m_motor->executaTempoReal();

	// Sincroniza o novo histohrico com a GUI preservando a posicao do tick
	sincronizarComEngine();

	// IMPORTANTE : REDEFINIR O M_TOTALTICKS
	m_totalTicks = static_cast<int>(m_historico.size());
}

// Metodo estatico para registrar erros e avisos de qualquer lugar do projeto
void GerenciadorGUI::registrarLog(TipoLog tipo, const std::string& mensagem)
{
	s_logs.push_back({ tipo, mensagem });
}

// Metodo estatico para limpar os registros de log
void GerenciadorGUI::limparLogs()
{
	s_logs.clear();
}

// Desenha a janela ImGui unica com o historico de erros e violacoes do usuario
void GerenciadorGUI::desenharJanelaLogs(ImVec2 pos, ImVec2 tam)
{
	if (!m_exibirLogs) return;

	ImGui::SetNextWindowPos(pos, ImGuiCond_Always);
	ImGui::SetNextWindowSize(tam, ImGuiCond_Always);

	ImGuiWindowFlags flags=ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse;

	if (ImGui::Begin("Console de Logs e Violacoes", &m_exibirLogs, flags))
	{
		if (ImGui::Button("Limpar Logs"))
		{
			limparLogs();
		}

		ImGui::SameLine();
		ImGui::TextDisabled("(Total: %zu mensagens)", s_logs.size());

		ImGui::Separator();

		// area rolavel contendo o historico de mensagens
		ImGui::BeginChild("ScrollRegionLogs", ImVec2(0, 0), false, ImGuiWindowFlags_HorizontalScrollbar);

		for (size_t i = 0; i < s_logs.size(); i++)
		{
			const ItemLog& log = s_logs[i];

			// Define a cor de acordo com o tipo de mensagem
			if (log.tipo == TipoLog::ERRO)
			{
				// Vermelho pras de erro
				ImGui::TextColored(ImVec4(1.0f, 0.3f, 0.3f, 1.0f), "[ERRO] %s", log.mensagem.c_str());
			}
			else if (log.tipo == TipoLog::AVISO)
			{
				// Amarelo pras de aviso
				ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.2f, 1.0f), "[AVISO] %s", log.mensagem.c_str());
			}
			else
			{
				// Azul pras de info
				ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "[INFO] %s", log.mensagem.c_str());
			}
		}

		// Rola automaticamente para a mensagem mais recente quando novas mensagens chegarem
		if (ImGui::GetScrollY() >= ImGui::GetScrollMaxY())
		{
			ImGui::SetScrollHereY(1.0f);
		}

		ImGui::EndChild();
	}
	ImGui::End();
}

// Funcao utilitaria para corrigir atributos invalidos e registrar logs de uma soh vez
bool GerenciadorGUI::validarTarefa(TarefaGUI& t, const std::string& origem)
{
	bool teveCorrecao = false;

	int correcao = 1;
	for (size_t j = 0; j < correcao; j++)
	{
		for (size_t i = 0; i < m_tarefas.size(); i++)
		{
			// Fazemos o primeiro teste para impedir de comparar com si propria
			if (&t != &m_tarefas.at(i) && t.id == m_tarefas.at(i).id)		// ID REPETIDO EH PROIBIDO
			{
				registrarLog(TipoLog::ERRO, origem + " - Tarefa " + t.id + ": ID repetido. Ajustado para" + m_tarefas.at(i).id + "1");
				t.id = m_tarefas.at(i).id + "1";
				teveCorrecao = true;
				correcao++;
			}
		}
	}

	// Sincroniza flag e tipo de servidor pelo prefixo do ID (caso tenha sido adicionado/editado manualmente na tabela)
	if (t.id.size() >= 2)
	{
		char c0 = static_cast<char>(std::toupper(static_cast<unsigned char>(t.id[0])));
		char c1 = static_cast<char>(std::toupper(static_cast<unsigned char>(t.id[1])));

		if (c0 == 'P' && c1 == 'S')
		{
			t.tarefaServidor = true;
			t.tipoServidor = TipoServidor::PS;
		}
		else if (c0 == 'D' && c1 == 'S')
		{
			t.tarefaServidor = true;
			t.tipoServidor = TipoServidor::DS;
		}
		else if (c0 == 'B' && c1 == 'S')
		{
			t.tarefaServidor = true;
			t.tipoServidor = TipoServidor::BS;
		}
		else if (c0 == 'S' && c1 == 'S')
		{
			t.tarefaServidor = true;
			t.tipoServidor = TipoServidor::SS;
		}
		else
		{
			t.tarefaServidor = false;
			t.tipoServidor = TipoServidor::NENHUM;
		}
	}
	else
	{
		t.tarefaServidor = false;
		t.tipoServidor = TipoServidor::NENHUM;
	}

	if (t.duracao <= 0) // DURACAO NAO POSITIVA EH PROIBIDA
	{
		registrarLog(TipoLog::ERRO, origem + " - Tarefa " + t.id + ": Duracao invalida (" + std::to_string(t.duracao) + "). Ajustada para 1.");
		t.duracao = 1;
		teveCorrecao = true;
	}

	if (t.periodo == 0) // Periodo igual a zero representa aperiodica
	{
		registrarLog(TipoLog::INFO, origem + " - Tarefa " + t.id + ": Tarefa aperiodica (" + std::to_string(t.periodo) + ").");
	}

	if (t.periodo < 0) // Periodo igual a menos um representa esporadica
	{
		registrarLog(TipoLog::INFO, origem + " - Tarefa " + t.id + ": Tarefa esporadica (" + std::to_string(t.periodo) + ").");

		// Verificacoes para tarefas esporadicas (elas sao cheias de frescuras)

		Leitor leitor;
		std::vector<int> instantes = leitor.criarVetorInstantes(t.stringInstantes, t.id);

		if (instantes.empty())
		{
			// Verificacao da existencia dos instantes
			registrarLog(TipoLog::ERRO, origem + " - Tarefa " + t.id + ": Tarefa esporadica precisa ter pelo menos um instante. Ajustado para instante 0.");
			instantes.push_back(0);
			teveCorrecao = true;
		}

		for (size_t i = 0; i < instantes.size(); i++)
		{
			// Verificacao da positividade dos instantes
			if (instantes[i] < 0)
			{
				registrarLog(TipoLog::ERRO, origem + " - Tarefa " + t.id + ": Instante (" + std::to_string(instantes[i]) + ") nao pode ser negativo. Ajustado para 0.");
				instantes[i] = 0;
				teveCorrecao = true;
			}
		}

		std::sort(instantes.begin(), instantes.end());

		// Mantem no maximo 100 instantes validados
		if (instantes.size() > 100)
		{
			instantes.resize(100);
			teveCorrecao = true;
		}

		int periodoMinimo = std::abs(t.periodo);
		for (size_t i = 0; i + 1 < instantes.size(); i++)
		{
			// Verificacao do intervalo minimo entre os instantes
			if (instantes[i + 1] - instantes[i] < periodoMinimo)
			{
				int instanteCorrigido = instantes[i] + periodoMinimo;
				registrarLog(TipoLog::ERRO, origem + " - Tarefa " + t.id + ": Intervalo entre instantes (" +
					std::to_string(instantes[i]) + " e " + std::to_string(instantes[i + 1]) +
					") menor que o periodo minimo (" + std::to_string(periodoMinimo) + "). Instante ajustado para " + std::to_string(instanteCorrigido) + ".");
				instantes[i + 1] = instanteCorrigido;
				teveCorrecao = true;
			}
		}

		// Atualiza a string da GUI com os instantes validados/corrigidos
		std::string instantesLimitados;
		for (size_t i = 0; i < instantes.size(); i++)
		{
			if (i > 0) instantesLimitados += ",";
			instantesLimitados += std::to_string(instantes[i]);
		}
		t.stringInstantes = instantesLimitados;
	}

	if (t.periodo > 0 && t.prazo <= 0) // Apenas periodicas exigem prazo > 0
	{
		registrarLog(TipoLog::ERRO, origem + " - Tarefa " + t.id + ": Prazo invalido (" + std::to_string(t.prazo) + "). Ajustado para 1.");
		t.prazo = 1;
		teveCorrecao = true;
	}
	else if (t.periodo <= 0 && t.prazo < 0) // Aperiodica/esporadica pode ter prazo 0 (sem deadline), mas nao negativo
	{
		registrarLog(TipoLog::ERRO, origem + " - Tarefa " + t.id + ": Prazo negativo (" + std::to_string(t.prazo) + "). Ajustado para 0.");
		t.prazo = 0;
		teveCorrecao = true;
	}

	if (t.ingresso < 0)	// Ingresso menor que zero nao eh permitido (negativo)
	{
		registrarLog(TipoLog::ERRO, origem + " - Tarefa " + t.id + ": Ingresso negativo (" + std::to_string(t.ingresso) + "). Ajustado para 0.");
		t.ingresso = 0;
		teveCorrecao = true;
	}

	if (t.periodo > 0)
	{
		// Duracao maior que o Periodo 
		if (t.duracao > t.periodo)
		{
			registrarLog(TipoLog::ERRO, origem + " - Tarefa " + t.id + ": Duracao (" + std::to_string(t.duracao) + ") maior que o Periodo (" + std::to_string(t.periodo) + "). Duracao ajustada para " + std::to_string(t.periodo) + ".");
			t.duracao = t.periodo;
			teveCorrecao = true;
		}

		// Prazo menor que duracao nao eh permitido 
		if (t.prazo < t.duracao)
		{
			registrarLog(TipoLog::ERRO, origem + " - Tarefa " + t.id + ": Prazo (" + std::to_string(t.prazo) + ") menor que duracao (" + std::to_string(t.duracao) + "). Ajustados para serem iguais.");
			t.prazo = t.duracao;
			teveCorrecao = true;
		}

		// Prazo maior que o Periodo nao pode tambem
		if (t.prazo > t.periodo)
		{
			registrarLog(TipoLog::AVISO, origem + " - Tarefa " + t.id + ": Prazo (" + std::to_string(t.prazo) + ") maior que o Periodo (" + std::to_string(t.periodo) + "). Prazo ajustado para " + std::to_string(t.periodo) + ".");
			t.prazo = t.periodo;
			teveCorrecao = true;
		}
	}

	// TRATAMENTO DA COR HEXADECIMAL

	size_t tamCor = std::strlen(t.cor);

	// Se o arquivo/usuario informou a cor no formato de 6 caracteres sem #
	// arrumamos adicionando o # automaticamente para o renderizador sem registrar log de erro.
	if (tamCor == 6)
	{
		bool todosHex = true;
		for (size_t k = 0; k < 6; k++)
		{
			if (!std::isxdigit(static_cast<unsigned char>(t.cor[k])))
			{
				todosHex = false;
				break;
			}
		}

		if (todosHex)
		{
			char bufferCor[8];
			// Coloca o # antes da string
			snprintf(bufferCor, sizeof(bufferCor), "#%s", t.cor);
			strncpy(t.cor, bufferCor, sizeof(t.cor) - 1);
			t.cor[sizeof(t.cor) - 1] = '\0';
			tamCor = std::strlen(t.cor); // Atualiza para 7 caracteres
		}
	}

	// Validacao de ver se a cor final no formato #RRGGBB eh valida
	bool corInvalida = false;

	// Deve ter exatamente 7 caracteres e comecar com #
	if (tamCor != 7 || t.cor[0] != '#')
	{
		corInvalida = true;
	}
	else
	{
		// Verifica se os 6 caracteres seguintes sao digitos hexadecimais validos
		for (size_t k = 1; k < 7; k++)
		{
			// A funcao isxdigit checa se o digito eh um caracter hexadecimal valido
			if (!std::isxdigit(static_cast<unsigned char>(t.cor[k])))
			{
				corInvalida = true;
				break;
			}
		}
	}

	if (corInvalida)
	{
		registrarLog(TipoLog::ERRO, origem + " - Tarefa " + t.id + ": Formato de cor invalido (" + std::string(t.cor) + "). Redefinida para a cor padrao #FF5733.");

		const char* corPadrao = "#FF5733";
		strncpy(t.cor, corPadrao, sizeof(t.cor) - 1);
		t.cor[sizeof(t.cor) - 1] = '\0';

		teveCorrecao = true;
	}

	// Validacao pra impedir que tenha cor repetida
	bool corRepetida = false;
	for (size_t i = 0; i < m_tarefas.size(); i++)
	{
		// Compara a cor ignorando a propria tarefa
		if (&t != &m_tarefas.at(i) && std::string(t.cor) == std::string(m_tarefas.at(i).cor))
		{
			corRepetida = true;
			break;
		}
	}

	if (corRepetida)
	{
		std::string corAntiga = t.cor;

		// Paleta de cores reserva para fazer a substituicao
		const std::vector<std::string> paletaCoresReserva = { "#FF5733", "#33FF57", "#3357FF", "#F39C12", "#8E44AD", "#1ABC9C", "#D35400", "#2C3E50", "#E74C3C", "#3498DB", "#2ECC71", "#F1C40F" };

		// Procura uma cor da paleta que ainda nao esteja em uso por nenhuma outra tarefa
		std::string novaCorEncontrada = "";
		for (const auto& corOpcao : paletaCoresReserva)
		{
			bool emUso = false;
			for (size_t i = 0; i < m_tarefas.size(); i++)
			{
				// Verifica se a nova cor ja ta sendo usada
				if (&t != &m_tarefas.at(i) && corOpcao == std::string(m_tarefas.at(i).cor))
				{
					emUso = true;
					break;
				}
			}

			if (!emUso)
			{
				novaCorEncontrada = corOpcao;
				break;
			}
		}

		// PLANO B caso todas as cores da paleta ja estejam em uso, a gente cria uma cor nova
		if (novaCorEncontrada.empty())
		{
			//gera um hash numerico a partir da string
			std::size_t stringHash = std::hash<std::string>{}(t.id);
			// Multiplica o id por um numero e soma a outra pra adquirir uma cor hex baseada no id
			unsigned int hash = static_cast<unsigned int>(stringHash * 1664525 + 1013904223);
			char bufferHex[8];
			// Coloca no formato certo e faz os deslocamentos de bits
			snprintf(bufferHex, sizeof(bufferHex), "#%02X%02X%02X",
				(hash & 0xFF), ((hash >> 8) & 0xFF), ((hash >> 16) & 0xFF));
			novaCorEncontrada = bufferHex;
		}

		registrarLog(TipoLog::ERRO, origem + " - Tarefa " + t.id + ": Cor repetida (" + corAntiga + "). Redefinida para a cor unica " + novaCorEncontrada + ".");

		strncpy(t.cor, novaCorEncontrada.c_str(), sizeof(t.cor) - 1);
		t.cor[sizeof(t.cor) - 1] = '\0';

		teveCorrecao = true;
	}

	return teveCorrecao;
}